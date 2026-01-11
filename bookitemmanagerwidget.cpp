#include "bookitemmanagerwidget.h"
#include "ui_BookItemManagerWidget.h"
#include "connectdatabase.h"
#include <QSqlQuery>
#include <QSqlError>
#include <QInputDialog>
#include <QMessageBox>
#include <QDebug>
#include <QDateTime>
#include <QTimer>

BookItemManagerWidget::BookItemManagerWidget(QWidget *parent) : QWidget(parent), ui(new Ui::BookItemManagerWidget)
{
  ui->setupUi(this);

  if (!ConnectDataBase::GetInstance()->OpenDataBase())
  {
    qWarning() << "BookItemManagerWidget: 数据库未打开";
  }

  m_model = new QSqlTableModel(this);
  m_model->setTable("book_item");
  m_model->select();
  ui->tableView_bookItems->setModel(m_model);
  ui->tableView_bookItems->setSelectionBehavior(QAbstractItemView::SelectRows);
  ui->tableView_bookItems->setSelectionMode(QAbstractItemView::SingleSelection);
  ui->tableView_bookItems->setEditTriggers(QAbstractItemView::NoEditTriggers);

  // 使用 uic 自动 connectSlotsByName 连接 on_... 槽，避免重复调用

  loadISBNs();
  loadItems();
}

BookItemManagerWidget::~BookItemManagerWidget()
{
  delete ui;
}

void BookItemManagerWidget::loadISBNs()
{
  ui->comboBox_ISBN->clear();
  QSqlQuery q;
  if (!q.exec("SELECT DISTINCT isbn FROM book ORDER BY isbn"))
  {
    qWarning() << "loadISBNs failed:" << q.lastError().text();
    return;
  }
  ui->comboBox_ISBN->addItem("全部", QVariant());
  while (q.next())
  {
    ui->comboBox_ISBN->addItem(q.value(0).toString());
  }
}

void BookItemManagerWidget::loadItems()
{
  if (!m_model)
    return;
  QVariant data = ui->comboBox_ISBN->currentData();
  if (data.isValid())
  {
    QString isbn = ui->comboBox_ISBN->currentText();
    m_model->setFilter(QString("isbn = '%1'").arg(isbn));
  }
  else
  {
    m_model->setFilter("");
  }
  m_model->select();
}

void BookItemManagerWidget::on_comboBox_ISBN_currentIndexChanged(int)
{
  loadItems();
}

void BookItemManagerWidget::on_btn_refreshItems_clicked()
{
  loadISBNs();
  loadItems();
}

void BookItemManagerWidget::on_btn_addItem_clicked()
{
  bool ok;
  QString isbn = ui->comboBox_ISBN->currentText();
  if (ui->comboBox_ISBN->currentIndex() == 0)
  {
    // ask user to input ISBN
    isbn = QInputDialog::getText(this, tr("输入 ISBN"), tr("ISBN:"), QLineEdit::Normal, QString(), &ok);
    if (!ok || isbn.trimmed().isEmpty())
      return;
  }
  QString barcode = QInputDialog::getText(this, tr("输入 条码"), tr("条码:"), QLineEdit::Normal, QString(), &ok);
  if (!ok || barcode.trimmed().isEmpty())
    return;
  QString location = QInputDialog::getText(this, tr("输入 馆藏地点"), tr("馆藏地点:"), QLineEdit::Normal, QString(), &ok);
  if (!ok)
    location.clear();

  QSqlQuery q;
  QString sbarcode = barcode;
  sbarcode.replace("'", "''");
  QString sisbn = isbn;
  sisbn.replace("'", "''");
  QString slocation = location;
  slocation.replace("'", "''");
  // status is integer in DB (e.g. 0=available,1=borrowed)
  QString sql = QString("INSERT INTO book_item (barcode, isbn, location, status, create_time) VALUES ('%1', '%2', '%3', %4, NOW())")
                    .arg(sbarcode, sisbn, slocation, QString::number(0));
  if (!q.exec(sql))
  {
    QMessageBox::warning(this, tr("错误"), tr("添加副本失败: %1").arg(q.lastError().text()));
    return;
  }
  QTimer::singleShot(150, this, [this]()
                     {
    loadItems();
    if (m_model) m_model->select();
    ui->tableView_bookItems->viewport()->update(); });
}

void BookItemManagerWidget::on_btn_modifyItem_clicked()
{
  QModelIndex idx = ui->tableView_bookItems->currentIndex();
  if (!idx.isValid())
  {
    QMessageBox::information(this, tr("提示"), tr("请先选择一行"));
    return;
  }
  int row = idx.row();
  int colBarcode = m_model->fieldIndex("barcode");
  int colLocation = m_model->fieldIndex("location");
  QString barcode = m_model->data(m_model->index(row, colBarcode)).toString();
  QString location = m_model->data(m_model->index(row, colLocation)).toString();
  bool ok;
  QString newLocation = QInputDialog::getText(this, tr("修改馆藏地点"), tr("馆藏地点:"), QLineEdit::Normal, location, &ok);
  if (!ok)
    return;
  QSqlQuery q;
  QString snew = newLocation;
  snew.replace("'", "''");
  QString sbar = barcode;
  sbar.replace("'", "''");
  QString sql = QString("UPDATE book_item SET location = '%1', update_time = NOW() WHERE barcode = '%2'").arg(snew, sbar);
  if (!q.exec(sql))
    QMessageBox::warning(this, tr("错误"), q.lastError().text());
  QTimer::singleShot(150, this, [this]()
                     {
    loadItems();
    if (m_model) m_model->select();
    ui->tableView_bookItems->viewport()->update(); });
}

void BookItemManagerWidget::on_btn_deleteItem_clicked()
{
  QModelIndex idx = ui->tableView_bookItems->currentIndex();
  if (!idx.isValid())
  {
    QMessageBox::information(this, tr("提示"), tr("请先选择一行"));
    return;
  }
  int row = idx.row();
  int colBarcode = m_model->fieldIndex("barcode");
  QString barcode = m_model->data(m_model->index(row, colBarcode)).toString();
  if (QMessageBox::question(this, tr("确认删除"), tr("确定删除副本 %1 ?").arg(barcode)) != QMessageBox::Yes)
    return;
  QSqlQuery q;
  QString sbar = barcode;
  sbar.replace("'", "''");
  QString sql = QString("DELETE FROM book_item WHERE barcode = '%1'").arg(sbar);
  if (!q.exec(sql))
    QMessageBox::warning(this, tr("错误"), q.lastError().text());
  QTimer::singleShot(150, this, [this]()
                     {
    loadItems();
    if (m_model) m_model->select();
    ui->tableView_bookItems->viewport()->update(); });
}

void BookItemManagerWidget::on_btn_batchAddItems_clicked()
{
  bool ok;
  int count = QInputDialog::getInt(this, tr("批量添加副本"), tr("数量:"), 1, 1, 1000, 1, &ok);
  if (!ok || count <= 0)
    return;
  QString isbn = ui->comboBox_ISBN->currentText();
  if (ui->comboBox_ISBN->currentIndex() == 0)
  {
    isbn = QInputDialog::getText(this, tr("输入 ISBN"), tr("ISBN:"), QLineEdit::Normal, QString(), &ok);
    if (!ok || isbn.trimmed().isEmpty())
      return;
  }
  QString prefix = QInputDialog::getText(this, tr("条码前缀"), tr("前缀（留空使用时间戳）:"), QLineEdit::Normal, QString(), &ok);
  if (!ok)
    return;

  QSqlQuery q;
  for (int i = 0; i < count; ++i)
  {
    QString barcode = prefix.isEmpty() ? QString("%1_%2").arg(QDateTime::currentDateTime().toString("yyyyMMddHHmmss"), QString::number(i))
                                       : QString("%1%2").arg(prefix, QString::number(i + 1));
    QString sbarcode = barcode;
    sbarcode.replace("'", "''");
    QString sisbn2 = isbn;
    sisbn2.replace("'", "''");
    QString sql = QString("INSERT INTO book_item (barcode, isbn, location, status, create_time) VALUES ('%1', '%2', '', %3, NOW())").arg(sbarcode, sisbn2, QString::number(0));
    if (!q.exec(sql))
    {
      QMessageBox::warning(this, tr("错误"), tr("批量添加失败: %1").arg(q.lastError().text()));
      return;
    }
  }
  QTimer::singleShot(150, this, [this]()
                     {
    loadItems();
    if (m_model) m_model->select();
    ui->tableView_bookItems->viewport()->update(); });
}

void BookItemManagerWidget::refreshItems()
{
  // external refresh call: reload ISBNs and items, ensure model select
  loadISBNs();
  loadItems();
  if (m_model)
    m_model->select();
  ui->tableView_bookItems->viewport()->update();
}
