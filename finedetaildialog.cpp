#include "finedetaildialog.h"
#include "ui_FineDetailDialog.h"
#include "connectdatabase.h"
#include <QSqlQuery>
#include <QSqlError>
#include <QMessageBox>
#include <QDebug>

FineDetailDialog::FineDetailDialog(QWidget *parent) : QDialog(parent), ui(new Ui::FineDetailDialog)
{
  ui->setupUi(this);
  m_model = new QSqlTableModel(this);
  ui->tableView_fineDetails->setModel(m_model);
  connect(ui->btn_close, &QPushButton::clicked, this, &FineDetailDialog::accept);
}

FineDetailDialog::~FineDetailDialog() { delete ui; }

void FineDetailDialog::loadForReader(const QString &readerId)
{
  QString rid = readerId;
  rid.replace("'", "''");
  m_model->setTable("fine_record");
  m_model->setFilter(QString("reader_id = '%1'").arg(rid));
  m_model->select();
  ui->lbl_readerInfo->setText(tr("读者：%1").arg(readerId));
}

void FineDetailDialog::loadForBorrow(int borrowId)
{
  m_model->setTable("fine_record");
  m_model->setFilter(QString("borrow_id = %1").arg(QString::number(borrowId)));
  m_model->select();
  ui->lbl_borrowInfo->setText(tr("借阅ID：%1").arg(borrowId));
}
