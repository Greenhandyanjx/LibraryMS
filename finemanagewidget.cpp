#include "finemanagewidget.h"
#include "ui_FineManageWidget.h"
#include "connectdatabase.h"
#include <QSqlQuery>
#include <QSqlError>
#include <QMessageBox>
#include <QDebug>

FineManageWidget::FineManageWidget(QWidget *parent) : QWidget(parent), ui(new Ui::FineManageWidget)
{
  ui->setupUi(this);
  m_model = new QSqlTableModel(this);
  m_model->setTable("fine_record");
  m_model->setEditStrategy(QSqlTableModel::OnManualSubmit);
  ui->tableView_fines->setModel(m_model);

  // 使用 uic 自动 connectSlotsByName

  if (!ConnectDataBase::GetInstance()->OpenDataBase())
    qWarning() << "FineManageWidget: DB not open";
  m_model->select();
  updateTotalLabel();
}

FineManageWidget::~FineManageWidget() { delete ui; }

void FineManageWidget::on_btn_searchFine_clicked()
{
  QString rid = ui->le_readerId_search->text().trimmed();
  QString ridEsc = rid;
  ridEsc.replace("'", "''");
  if (ridEsc.isEmpty())
  {
    m_model->setFilter("");
  }
  else
  {
    m_model->setFilter(QString("reader_id = '%1'").arg(ridEsc));
  }
  m_model->select();
  updateTotalLabel();
}

void FineManageWidget::on_btn_payFine_clicked()
{
  QModelIndex idx = ui->tableView_fines->currentIndex();
  if (!idx.isValid())
  {
    QMessageBox::information(this, tr("提示"), tr("请先选择一条罚款记录"));
    return;
  }
  int row = idx.row();
  int id = m_model->data(m_model->index(row, 0)).toInt();
  QSqlQuery q;
  QString sql = QString("UPDATE fine_record SET paid = 1, pay_time = NOW() WHERE fine_id = %1").arg(QString::number(id));
  if (!q.exec(sql))
    QMessageBox::warning(this, tr("错误"), q.lastError().text());
  m_model->select();
  updateTotalLabel();
}

void FineManageWidget::on_btn_payAll_clicked()
{
  QString rid = ui->le_readerId_search->text().trimmed();
  QString ridEsc = rid;
  ridEsc.replace("'", "''");
  QSqlQuery q;
  QString sql;
  if (ridEsc.isEmpty())
    sql = "UPDATE fine_record SET paid = 1, pay_time = NOW() WHERE paid = 0";
  else
    sql = QString("UPDATE fine_record SET paid = 1, pay_time = NOW() WHERE reader_id = '%1' AND paid = 0").arg(ridEsc);
  if (!q.exec(sql))
    QMessageBox::warning(this, tr("错误"), q.lastError().text());
  m_model->select();
  updateTotalLabel();
}

void FineManageWidget::updateTotalLabel()
{
  double total = 0.0;
  for (int r = 0; r < m_model->rowCount(); ++r)
  {
    total += m_model->data(m_model->index(r, m_model->fieldIndex("amount"))).toDouble();
  }
  ui->lbl_totalFine->setText(tr("总罚款: %1").arg(QString::number(total, 'f', 2)));
}
