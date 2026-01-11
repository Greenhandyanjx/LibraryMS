#include "ReaderTypeManagerWidget.h"
#include "ui_ReaderTypeManagerWidget.h"

#include <QInputDialog>
#include <QSqlRecord>
#include <QSqlError>
#include <QSqlQuery>
#include <QMessageBox>

ReaderTypeManagerWidget::ReaderTypeManagerWidget(QWidget *parent)
    : QWidget(parent), ui(new Ui::ReaderTypeManagerWidget)
{
  ui->setupUi(this);
  loadModel();

  // 使用 uic 自动连接 on_... 槽，避免重复连接
}

ReaderTypeManagerWidget::~ReaderTypeManagerWidget()
{
  delete ui;
}

void ReaderTypeManagerWidget::loadModel()
{
  if (m_model)
    return;
  m_model = new QSqlTableModel(this);
  // 尝试常见表名 reader_type / reader_types
  if (QSqlDatabase::database().isValid())
  {
    // 优先使用 reader_type
    m_model->setTable("reader_type");
    if (!m_model->select())
    {
      m_model->setTable("reader_types");
      m_model->select();
    }
  }
  ui->tableView_readerTypes->setModel(m_model);
  ui->tableView_readerTypes->resizeColumnsToContents();
}

void ReaderTypeManagerWidget::on_btn_addType_clicked()
{
  bool ok = false;
  QString name = QInputDialog::getText(this, tr("添加读者类别"), tr("类别名称:"), QLineEdit::Normal, QString(), &ok);
  if (!ok || name.trimmed().isEmpty())
    return;
  name.replace("'", "''");

  QSqlQuery q;
  // 尝试常见列名 type_name / name
  QString sql = QString("INSERT INTO reader_type (type_name) VALUES ('%1')").arg(name);
  if (!q.exec(sql))
  {
    sql = QString("INSERT INTO reader_types (type_name) VALUES ('%1')").arg(name);
    if (!q.exec(sql))
    {
      sql = QString("INSERT INTO reader_type (name) VALUES ('%1')").arg(name);
      if (!q.exec(sql))
      {
        QMessageBox::critical(this, tr("错误"), tr("添加失败：%1").arg(q.lastError().text()));
        return;
      }
    }
  }
  if (m_model)
    m_model->select();
}

void ReaderTypeManagerWidget::on_btn_modifyType_clicked()
{
  QModelIndex idx = ui->tableView_readerTypes->currentIndex();
  if (!idx.isValid())
  {
    QMessageBox::information(this, tr("提示"), tr("请选择要编辑的记录"));
    return;
  }
  QString cur = ui->tableView_readerTypes->model()->data(idx.siblingAtColumn(1)).toString();
  bool ok = false;
  QString name = QInputDialog::getText(this, tr("编辑读者类别"), tr("类别名称:"), QLineEdit::Normal, cur, &ok);
  if (!ok)
    return;
  name.replace("'", "''");

  // 尝试更新通过主键
  QSqlRecord rec = m_model->record(idx.row());
  QString pkName;
  for (int i = 0; i < rec.count(); ++i)
  {
    if (rec.fieldName(i).toLower().endsWith("id"))
    {
      pkName = rec.fieldName(i);
      break;
    }
  }
  if (pkName.isEmpty())
  {
    QMessageBox::warning(this, tr("警告"), tr("无法定位主键，编辑失败"));
    return;
  }
  QVariant pk = rec.value(pkName);
  QSqlQuery q;
  QString sql = QString("UPDATE reader_type SET type_name = '%1' WHERE %2 = %3").arg(name).arg(pkName).arg(pk.toString());
  if (!q.exec(sql))
  {
    sql = QString("UPDATE reader_types SET type_name = '%1' WHERE %2 = %3").arg(name).arg(pkName).arg(pk.toString());
    if (!q.exec(sql))
    {
      sql = QString("UPDATE reader_type SET name = '%1' WHERE %2 = %3").arg(name).arg(pkName).arg(pk.toString());
      if (!q.exec(sql))
      {
        QMessageBox::critical(this, tr("错误"), tr("更新失败：%1").arg(q.lastError().text()));
        return;
      }
    }
  }
  if (m_model)
    m_model->select();
}

void ReaderTypeManagerWidget::on_btn_deleteType_clicked()
{
  QModelIndex idx = ui->tableView_readerTypes->currentIndex();
  if (!idx.isValid())
  {
    QMessageBox::information(this, tr("提示"), tr("请选择要删除的记录"));
    return;
  }
  if (QMessageBox::question(this, tr("确认"), tr("确认删除选中记录？")) != QMessageBox::Yes)
    return;

  QSqlRecord rec = m_model->record(idx.row());
  QString pkName;
  for (int i = 0; i < rec.count(); ++i)
  {
    if (rec.fieldName(i).toLower().endsWith("id"))
    {
      pkName = rec.fieldName(i);
      break;
    }
  }
  if (pkName.isEmpty())
  {
    QMessageBox::warning(this, tr("警告"), tr("无法定位主键，删除失败"));
    return;
  }
  QVariant pk = rec.value(pkName);
  QSqlQuery q;
  QString sql = QString("DELETE FROM reader_type WHERE %1 = %2").arg(pkName).arg(pk.toString());
  if (!q.exec(sql))
  {
    sql = QString("DELETE FROM reader_types WHERE %1 = %2").arg(pkName).arg(pk.toString());
    if (!q.exec(sql))
    {
      QMessageBox::critical(this, tr("错误"), tr("删除失败：%1").arg(q.lastError().text()));
      return;
    }
  }
  if (m_model)
    m_model->select();
}
