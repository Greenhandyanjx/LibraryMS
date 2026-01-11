#include "UserManageWidget.h"
#include "ui_UserManageWidget.h"

#include <QInputDialog>
#include <QSqlRecord>
#include <QSqlError>
#include <QSqlQuery>
#include <QMessageBox>
#include <QCryptographicHash>
#include <QFormLayout>
#include <QDialog>
#include <QDialogButtonBox>
#include <QLineEdit>

UserManageWidget::UserManageWidget(QWidget *parent)
    : QWidget(parent), ui(new Ui::UserManageWidget)
{
  ui->setupUi(this);
  loadModel();

  // 使用 uic 自动连接 on_... 槽，避免重复连接导致动作执行两次
}

UserManageWidget::~UserManageWidget()
{
  delete ui;
}

void UserManageWidget::loadModel()
{
  if (m_model)
    return;
  m_model = new QSqlTableModel(this);
  m_model->setTable("sys_user");
  m_model->select();
  ui->tableView_users->setModel(m_model);
  ui->tableView_users->resizeColumnsToContents();
}

QString UserManageWidget::detectPasswordColumn(QSqlRecord rec) const
{
  if (rec.indexOf("password_hash") != -1)
    return "password_hash";
  if (rec.indexOf("passwordhash") != -1)
    return "passwordhash";
  if (rec.indexOf("password") != -1)
    return "password";
  return QString();
}

void UserManageWidget::on_btn_addUser_clicked()
{
  QDialog dlg(this);
  dlg.setWindowTitle(tr("添加用户"));
  QFormLayout form(&dlg);
  QLineEdit *le_user = new QLineEdit(&dlg);
  QLineEdit *le_pwd = new QLineEdit(&dlg);
  QLineEdit *le_real = new QLineEdit(&dlg);
  le_pwd->setEchoMode(QLineEdit::Password);
  form.addRow(tr("用户名:"), le_user);
  form.addRow(tr("初始密码:"), le_pwd);
  form.addRow(tr("真实姓名:"), le_real);
  QDialogButtonBox bb(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dlg);
  form.addWidget(&bb);
  connect(&bb, &QDialogButtonBox::accepted, &dlg, &QDialog::accept);
  connect(&bb, &QDialogButtonBox::rejected, &dlg, &QDialog::reject);
  if (dlg.exec() != QDialog::Accepted)
    return;

  QString username = le_user->text().trimmed();
  QString pwd = le_pwd->text();
  QString realname = le_real->text().trimmed();
  if (username.isEmpty() || pwd.isEmpty())
  {
    QMessageBox::warning(this, tr("提示"), tr("请输入用户名和密码"));
    return;
  }
  QString hash = QString::fromUtf8(QCryptographicHash::hash(pwd.toUtf8(), QCryptographicHash::Sha256).toHex());

  // 动态检测列名并插入
  QSqlQuery qc;
  QString passCol = "password_hash";
  QString realCol = "real_name";
  if (qc.exec("SELECT * FROM sys_user LIMIT 1"))
  {
    QSqlRecord rec = qc.record();
    if (rec.indexOf("password_hash") != -1)
      passCol = "password_hash";
    else if (rec.indexOf("passwordhash") != -1)
      passCol = "passwordhash";
    else if (rec.indexOf("password") != -1)
      passCol = "password";

    if (rec.indexOf("real_name") != -1)
      realCol = "real_name";
    else if (rec.indexOf("realname") != -1)
      realCol = "realname";
    else if (rec.indexOf("realName") != -1)
      realCol = "realName";
    else if (rec.indexOf("name") != -1)
      realCol = "name";
  }

  QString u = username;
  u.replace("'", "''");
  QString h = hash;
  h.replace("'", "''");
  QString r = realname;
  r.replace("'", "''");
  QString sql = QString("INSERT INTO sys_user (username, %1, %2, role, status, create_time) VALUES ('%3', '%4', '%5', 'operator', 1, NOW())")
                    .arg(passCol)
                    .arg(realCol)
                    .arg(u)
                    .arg(h)
                    .arg(r);
  QSqlQuery q;
  if (!q.exec(sql))
  {
    QMessageBox::critical(this, tr("错误"), tr("添加用户失败：%1").arg(q.lastError().text()));
    return;
  }
  if (m_model)
    m_model->select();
}

void UserManageWidget::on_btn_modifyUser_clicked()
{
  QModelIndex idx = ui->tableView_users->currentIndex();
  if (!idx.isValid())
  {
    QMessageBox::information(this, tr("提示"), tr("请选择要编辑的用户"));
    return;
  }
  QSqlRecord rec = m_model->record(idx.row());
  int unameIdx = rec.indexOf("username");
  int realIdx = (rec.indexOf("real_name") != -1) ? rec.indexOf("real_name") : rec.indexOf("realname");
  QString curUser = (unameIdx != -1) ? rec.value(unameIdx).toString() : QString();
  QString curReal = (realIdx != -1) ? rec.value(realIdx).toString() : QString();

  QDialog dlg(this);
  dlg.setWindowTitle(tr("编辑用户"));
  QFormLayout form(&dlg);
  QLineEdit *le_user = new QLineEdit(&dlg);
  le_user->setText(curUser);
  QLineEdit *le_real = new QLineEdit(&dlg);
  le_real->setText(curReal);
  form.addRow(tr("用户名:"), le_user);
  form.addRow(tr("真实姓名:"), le_real);
  QDialogButtonBox bb(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dlg);
  form.addWidget(&bb);
  connect(&bb, &QDialogButtonBox::accepted, &dlg, &QDialog::accept);
  connect(&bb, &QDialogButtonBox::rejected, &dlg, &QDialog::reject);
  if (dlg.exec() != QDialog::Accepted)
    return;

  QString newUser = le_user->text().trimmed();
  newUser.replace("'", "''");
  QString newReal = le_real->text().trimmed();
  newReal.replace("'", "''");

  QString pkName;
  for (int i = 0; i < rec.count(); ++i)
    if (rec.fieldName(i).toLower().endsWith("id"))
    {
      pkName = rec.fieldName(i);
      break;
    }
  if (pkName.isEmpty())
  {
    QMessageBox::warning(this, tr("警告"), tr("无法定位主键，编辑失败"));
    return;
  }
  QVariant pk = rec.value(pkName);

  QSqlQuery q;
  QString sql = QString("UPDATE sys_user SET username = '%1' WHERE %2 = %3").arg(newUser).arg(pkName).arg(pk.toString());
  if (!q.exec(sql))
  {
    QMessageBox::critical(this, tr("错误"), tr("更新失败：%1").arg(q.lastError().text()));
    return;
  }
  if (!newReal.isEmpty())
  {
    QString realCol = "real_name";
    if (rec.indexOf("real_name") == -1)
      realCol = (rec.indexOf("realname") != -1) ? "realname" : realCol;
    QString sql2 = QString("UPDATE sys_user SET %1 = '%2' WHERE %3 = %4").arg(realCol).arg(newReal).arg(pkName).arg(pk.toString());
    q.exec(sql2);
  }
  if (m_model)
    m_model->select();
}

void UserManageWidget::on_btn_resetPwd_clicked()
{
  QModelIndex idx = ui->tableView_users->currentIndex();
  if (!idx.isValid())
  {
    QMessageBox::information(this, tr("提示"), tr("请选择要重置密码的用户"));
    return;
  }
  if (QMessageBox::question(this, tr("确认"), tr("确认将选中用户的密码重置为 123456？")) != QMessageBox::Yes)
    return;
  QSqlRecord rec = m_model->record(idx.row());
  QString passCol = detectPasswordColumn(rec);
  if (passCol.isEmpty())
  {
    QMessageBox::warning(this, tr("警告"), tr("无法检测到密码列，重置失败"));
    return;
  }
  QString pkName;
  for (int i = 0; i < rec.count(); ++i)
    if (rec.fieldName(i).toLower().endsWith("id"))
    {
      pkName = rec.fieldName(i);
      break;
    }
  if (pkName.isEmpty())
  {
    QMessageBox::warning(this, tr("警告"), tr("无法定位主键，重置失败"));
    return;
  }
  QVariant pk = rec.value(pkName);
  QString newHash = QString::fromUtf8(QCryptographicHash::hash(QString("123456").toUtf8(), QCryptographicHash::Sha256).toHex());
  QString sql = QString("UPDATE sys_user SET %1 = '%2' WHERE %3 = %4").arg(passCol).arg(newHash).arg(pkName).arg(pk.toString());
  QSqlQuery q;
  if (!q.exec(sql))
  {
    QMessageBox::critical(this, tr("错误"), tr("重置失败：%1").arg(q.lastError().text()));
    return;
  }
  QMessageBox::information(this, tr("成功"), tr("已将密码重置为 123456"));
  if (m_model)
    m_model->select();
}

void UserManageWidget::on_btn_deleteUser_clicked()
{
  QModelIndex idx = ui->tableView_users->currentIndex();
  if (!idx.isValid())
  {
    QMessageBox::information(this, tr("提示"), tr("请选择要删除的用户"));
    return;
  }
  if (QMessageBox::question(this, tr("确认"), tr("确认删除选中用户？")) != QMessageBox::Yes)
    return;
  QSqlRecord rec = m_model->record(idx.row());
  QString pkName;
  for (int i = 0; i < rec.count(); ++i)
    if (rec.fieldName(i).toLower().endsWith("id"))
    {
      pkName = rec.fieldName(i);
      break;
    }
  if (pkName.isEmpty())
  {
    QMessageBox::warning(this, tr("警告"), tr("无法定位主键，删除失败"));
    return;
  }
  QVariant pk = rec.value(pkName);
  QSqlQuery q;
  QString sql = QString("DELETE FROM sys_user WHERE %1 = %2").arg(pkName).arg(pk.toString());
  if (!q.exec(sql))
  {
    QMessageBox::critical(this, tr("错误"), tr("删除失败：%1").arg(q.lastError().text()));
    return;
  }
  if (m_model)
    m_model->select();
}
