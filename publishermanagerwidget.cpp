#include "publishermanagerwidget.h"
#include "ui_PublisherManagerWidget.h"
#include "connectdatabase.h"

#include <QSqlTableModel>
#include <QMessageBox>
#include <QFormLayout>
#include <QDialogButtonBox>
#include <QLineEdit>
#include <QDebug>

PublisherManagerWidget::PublisherManagerWidget(QWidget *parent)
    : QWidget(parent), ui(new Ui::PublisherManagerWidget)
{
  ui->setupUi(this);

  ConnectDataBase *db = ConnectDataBase::GetInstance();
  if (!db || !db->OpenDataBase())
  {
    qWarning() << "PublisherManagerWidget: 数据库未打开";
  }

  m_model = new QSqlTableModel(this);
  m_model->setTable("publisher");
  m_model->setEditStrategy(QSqlTableModel::OnManualSubmit);

  ui->tableView_publishers->setModel(m_model);
  ui->tableView_publishers->setSelectionBehavior(QAbstractItemView::SelectRows);
  ui->tableView_publishers->setSelectionMode(QAbstractItemView::SingleSelection);
  ui->tableView_publishers->setEditTriggers(QAbstractItemView::NoEditTriggers);

  // 使用 uic 自动连接 on_... 槽

  loadPublishers();
}

PublisherManagerWidget::~PublisherManagerWidget()
{
  delete ui;
}

void PublisherManagerWidget::loadPublishers()
{
  QString filter;
  QString key = ui->le_searchPub->text().trimmed();
  if (!key.isEmpty())
  {
    filter = QString("(pub_name LIKE '%%1%' OR address LIKE '%%1%')").arg(key);
  }
  m_model->setFilter(filter);
  m_model->select();
  m_model->setHeaderData(0, Qt::Horizontal, tr("编号"));
  m_model->setHeaderData(1, Qt::Horizontal, tr("名称"));
  m_model->setHeaderData(2, Qt::Horizontal, tr("地址"));
  m_model->setHeaderData(3, Qt::Horizontal, tr("电话"));
  m_model->setHeaderData(4, Qt::Horizontal, tr("联系人"));
}

void PublisherManagerWidget::on_btn_refreshPublisher_clicked()
{
  loadPublishers();
}

void PublisherManagerWidget::on_le_searchPub_returnPressed()
{
  loadPublishers();
}

void PublisherManagerWidget::on_btn_addPublisher_clicked()
{
  QDialog dlg(this);
  dlg.setWindowTitle(tr("添加出版社"));
  QFormLayout form(&dlg);
  QLineEdit le_name(&dlg), le_addr(&dlg), le_phone(&dlg), le_contact(&dlg);
  form.addRow(tr("名称:"), &le_name);
  form.addRow(tr("地址:"), &le_addr);
  form.addRow(tr("电话:"), &le_phone);
  form.addRow(tr("联系人:"), &le_contact);
  QDialogButtonBox bb(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dlg);
  form.addWidget(&bb);
  connect(&bb, &QDialogButtonBox::accepted, &dlg, &QDialog::accept);
  connect(&bb, &QDialogButtonBox::rejected, &dlg, &QDialog::reject);

  if (dlg.exec() != QDialog::Accepted)
    return;

  QString name = le_name.text().trimmed();
  if (name.isEmpty())
  {
    QMessageBox::warning(this, tr("提示"), tr("名称不能为空"));
    return;
  }

  QSqlQuery q;
  QString sname = name;
  sname.replace("'", "''");
  QString saddr = le_addr.text().trimmed();
  saddr.replace("'", "''");
  QString sphone = le_phone.text().trimmed();
  sphone.replace("'", "''");
  QString scontact = le_contact.text().trimmed();
  scontact.replace("'", "''");
  QString sql = QString("INSERT INTO publisher (pub_name, address, phone, contact) VALUES ('%1', '%2', '%3', '%4')")
                    .arg(sname, saddr, sphone, scontact);
  if (!q.exec(sql))
    QMessageBox::critical(this, tr("错误"), q.lastError().text());
  else
    loadPublishers();
}

void PublisherManagerWidget::on_btn_modifyPublisher_clicked()
{
  QModelIndex idx = ui->tableView_publishers->currentIndex();
  if (!idx.isValid())
  {
    QMessageBox::information(this, tr("提示"), tr("请先选择一行记录"));
    return;
  }
  int row = idx.row();
  int id = m_model->data(m_model->index(row, 0)).toInt();
  QString name = m_model->data(m_model->index(row, 1)).toString();
  QString addr = m_model->data(m_model->index(row, 2)).toString();
  QString phone = m_model->data(m_model->index(row, 3)).toString();
  QString contact = m_model->data(m_model->index(row, 4)).toString();

  QDialog dlg(this);
  dlg.setWindowTitle(tr("修改出版社"));
  QFormLayout form(&dlg);
  QLineEdit le_name(name, &dlg), le_addr(addr, &dlg), le_phone(phone, &dlg), le_contact(contact, &dlg);
  form.addRow(tr("名称:"), &le_name);
  form.addRow(tr("地址:"), &le_addr);
  form.addRow(tr("电话:"), &le_phone);
  form.addRow(tr("联系人:"), &le_contact);
  QDialogButtonBox bb(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dlg);
  form.addWidget(&bb);
  connect(&bb, &QDialogButtonBox::accepted, &dlg, &QDialog::accept);
  connect(&bb, &QDialogButtonBox::rejected, &dlg, &QDialog::reject);

  if (dlg.exec() != QDialog::Accepted)
    return;

  QSqlQuery q;
  QString sname2 = le_name.text().trimmed();
  sname2.replace("'", "''");
  QString saddr2 = le_addr.text().trimmed();
  saddr2.replace("'", "''");
  QString sphone2 = le_phone.text().trimmed();
  sphone2.replace("'", "''");
  QString scontact2 = le_contact.text().trimmed();
  scontact2.replace("'", "''");
  QString sql = QString("UPDATE publisher SET pub_name = '%1', address = '%2', phone = '%3', contact = '%4', update_time = NOW() WHERE pub_id = %5")
                    .arg(sname2, saddr2, sphone2, scontact2, QString::number(id));
  if (!q.exec(sql))
    QMessageBox::critical(this, tr("错误"), q.lastError().text());
  else
    loadPublishers();
}

void PublisherManagerWidget::on_btn_deletePublisher_clicked()
{
  QModelIndex idx = ui->tableView_publishers->currentIndex();
  if (!idx.isValid())
  {
    QMessageBox::information(this, tr("提示"), tr("请先选择一行记录"));
    return;
  }
  int row = idx.row();
  int id = m_model->data(m_model->index(row, 0)).toInt();
  if (QMessageBox::question(this, tr("确认删除"), tr("确定删除出版社 %1 ?").arg(id)) != QMessageBox::Yes)
    return;
  QSqlQuery q;
  QString sql = QString("DELETE FROM publisher WHERE pub_id = %1").arg(QString::number(id));
  if (!q.exec(sql))
    QMessageBox::critical(this, tr("错误"), q.lastError().text());
  else
    loadPublishers();
}
