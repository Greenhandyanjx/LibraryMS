#include "borrowwidget.h"
#include "ui_BorrowWidget.h"
#include "connectdatabase.h"
#include <QSqlQuery>
#include <QSqlError>
#include <QMessageBox>
#include <QDebug>
#include <QSqlDatabase>
#include <QInputDialog>

static QString findAvailableBarcodeByISBN(const QString &isbn)
{
  QSqlQuery q;
  QString sisbn = isbn;
  sisbn.replace("'", "''");
  // 在 schema 中: book_item.status: 1=在馆 2=借出
  QString sql = QString("SELECT bi.barcode, b.title FROM book_item bi LEFT JOIN book b ON bi.isbn = b.isbn WHERE bi.isbn = '%1' AND bi.status = 1 LIMIT 1").arg(sisbn);
  if (!q.exec(sql))
  {
    qWarning() << "查找ISBN时执行SQL失败:" << q.lastError().text();
    return QString();
  }
  if (q.next())
    return q.value(0).toString();
  return QString();
}

BorrowWidget::BorrowWidget(QWidget *parent) : QWidget(parent), ui(new Ui::BorrowWidget)
{
  ui->setupUi(this);
  m_borrowModel = new QStandardItemModel(this);
  m_recordModel = new QSqlQueryModel(this);
  m_borrowModel->setHorizontalHeaderLabels({tr("条码"), tr("书名/ISBN")});
  ui->tableView_borrowingList->setModel(m_borrowModel);
  // borrow records view
  if (ui->tableView_borrowRecords)
    ui->tableView_borrowRecords->setModel(m_recordModel);

  // 使用 uic 自动连接 on_... 槽，避免重复触发

  if (!ConnectDataBase::GetInstance()->OpenDataBase())
  {
    qWarning() << "BorrowWidget: 数据库未打开";
  }
  ui->tableView_borrowingList->setAlternatingRowColors(true);
  ui->tableView_borrowingList->setSelectionBehavior(QAbstractItemView::SelectRows);
  ui->tableView_borrowingList->setEditTriggers(QAbstractItemView::NoEditTriggers);
  ui->tableView_borrowingList->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);

  // 允许双击移除待借项（可选）
  connect(ui->tableView_borrowingList, &QTableView::doubleClicked, this, [this](const QModelIndex &index){
      if (index.isValid()) {
          m_borrowModel->removeRow(index.row());
      }
  });

  // 确认借出按钮快捷键 F5
  ui->btn_confirmBorrow->setShortcut(QKeySequence(Qt::Key_F5));
}

BorrowWidget::~BorrowWidget()
{
  delete ui;
}

void BorrowWidget::loadReaderInfo(const QString &readerId)
{
  ui->lbl_readerName->setText(tr("姓名："));
  ui->lbl_readerType->setText(tr("类型："));
  ui->lbl_borrowedCount->setText(tr("已借："));
  if (readerId.trimmed().isEmpty())
    return;
  QSqlQuery q;
  QString rid = readerId;
  rid.replace("'", "''");
  QString sql = QString("SELECT r.reader_name, r.type_id, rt.type_name, r.borrowed_count FROM reader r LEFT JOIN reader_type rt ON r.type_id = rt.type_id WHERE r.reader_id = '%1'").arg(rid);
  if (!q.exec(sql))
  {
    qWarning() << q.lastError().text();
    return;
  }
  if (q.next())
  {
    ui->lbl_readerName->setText(tr("姓名：%1").arg(q.value(0).toString()));
    ui->lbl_readerType->setText(tr("类型：%1").arg(q.value(2).toString()));
    ui->lbl_borrowedCount->setText(tr("已借：%1").arg(q.value(3).toInt()));
  }
  else
  {
    QMessageBox::warning(this, tr("未找到"), tr("无法找到读者 %1").arg(readerId));
    return;
  }
  // 统计当前未归还的借阅数（借阅表结构需存在 borrow_record 且返回时间列为 return_time 或 similar）
  QSqlQuery q2;
  if (q2.exec(QString("SELECT COUNT(*) FROM borrow_record WHERE reader_id = '%1' AND return_date IS NULL").arg(readerId)))
  {
    if (q2.next())
      ui->lbl_borrowedCount->setText(tr("已借：%1").arg(q2.value(0).toInt()));
  }
  // load current borrow_record entries for this reader
  loadBorrowRecords(readerId);
}

void BorrowWidget::loadBorrowRecords(const QString &readerId)
{
  if (!m_recordModel)
    return;
  QString rid = readerId;
  rid.replace("'", "''");
  QString sql = QString("SELECT br.borrow_id, br.reader_id, br.item_id, bi.barcode, b.title, br.borrow_date, br.due_date, br.return_date, br.status, br.operator FROM borrow_record br LEFT JOIN book_item bi ON br.item_id = bi.item_id LEFT JOIN book b ON bi.isbn = b.isbn WHERE br.reader_id = '%1' ORDER BY br.borrow_date DESC").arg(rid);
  m_recordModel->setQuery(sql);
  // set header labels to mirror table columns
  m_recordModel->setHeaderData(0, Qt::Horizontal, tr("borrow_id"));
  m_recordModel->setHeaderData(1, Qt::Horizontal, tr("reader_id"));
  m_recordModel->setHeaderData(2, Qt::Horizontal, tr("item_id"));
  m_recordModel->setHeaderData(3, Qt::Horizontal, tr("barcode"));
  m_recordModel->setHeaderData(4, Qt::Horizontal, tr("title"));
  m_recordModel->setHeaderData(5, Qt::Horizontal, tr("borrow_date"));
  m_recordModel->setHeaderData(6, Qt::Horizontal, tr("due_date"));
  m_recordModel->setHeaderData(7, Qt::Horizontal, tr("return_date"));
  m_recordModel->setHeaderData(8, Qt::Horizontal, tr("status"));
  m_recordModel->setHeaderData(9, Qt::Horizontal, tr("operator"));
  if (ui->tableView_borrowRecords)
    ui->tableView_borrowRecords->resizeColumnsToContents();
}

void BorrowWidget::on_le_readerId_returnPressed()
{
  QString id = ui->le_readerId->text().trimmed();
  if (id.isEmpty())
    return;
  m_currentReaderId = id;
  loadReaderInfo(id);
}

void BorrowWidget::on_le_barcode_returnPressed()
{
  QString barcode = ui->le_barcode->text().trimmed();
  if (barcode.isEmpty())
    return;
  // 查找副本并显示书名/ISBN
  QSqlQuery q;
  QString bcode = barcode;
  bcode.replace("'", "''");
  QString sql = QString("SELECT bi.item_id, b.title, bi.isbn, bi.status FROM book_item bi LEFT JOIN book b ON bi.isbn = b.isbn WHERE bi.barcode = '%1'").arg(bcode);
  if (!q.exec(sql))
  {
    QMessageBox::warning(this, tr("错误"), q.lastError().text());
    return;
  }
  if (q.next())
  {
    int itemId = q.value(0).toInt();
    QString title = q.value(1).toString();
    QString isbn = q.value(2).toString();
    int status = q.value(3).toInt();
    // schema: book_item.status 1=在馆(可借) 2=借出
    if (status != 1)
    {
      QMessageBox::information(this, tr("不可借"), tr("该副本当前不可借（状态=%1）").arg(status));
      return;
    }
    QList<QStandardItem *> row;
    // store item id in item's data for later use
    QStandardItem *itBarcode = new QStandardItem(barcode);
    itBarcode->setData(itemId, Qt::UserRole);
    row << itBarcode;
    row << new QStandardItem(title.isEmpty() ? isbn : title);
    m_borrowModel->appendRow(row);
    ui->le_barcode->clear();
  }
  else
  {
    QMessageBox::warning(this, tr("未找到"), tr("条码 %1 未找到").arg(barcode));
  }
}

void BorrowWidget::on_le_isbn_returnPressed()
{
  QString isbn = ui->le_isbn->text().trimmed();
  if (isbn.isEmpty())
    return;
  QString barcode = findAvailableBarcodeByISBN(isbn);
  if (barcode.isEmpty())
  {
    QMessageBox::warning(this, tr("未找到"), tr("ISBN %1 没有可借副本").arg(isbn));
    return;
  }
  // 将找到的可借条码加入借阅列表
  QSqlQuery q;
  QString bcode = barcode;
  bcode.replace("'", "''");
  QString sql = QString("SELECT b.title, bi.isbn, bi.status FROM book_item bi LEFT JOIN book b ON bi.isbn = b.isbn WHERE bi.barcode = '%1'").arg(bcode);
  if (!q.exec(sql))
  {
    QMessageBox::warning(this, tr("错误"), q.lastError().text());
    return;
  }
  if (q.next())
  {
    QString title = q.value(0).toString();
    int status = q.value(2).toInt();
    // get item_id so we can store it
    QSqlQuery qi;
    int itemId = -1;
    QString qit = QString("SELECT item_id FROM book_item WHERE barcode = '%1'").arg(bcode);
    if (qi.exec(qit) && qi.next())
      itemId = qi.value(0).toInt();
    if (status != 1)
    {
      QMessageBox::information(this, tr("不可借"), tr("该副本当前不可借（状态=%1）").arg(status));
      return;
    }
    QList<QStandardItem *> row;
    QStandardItem *itBarcode = new QStandardItem(barcode);
    itBarcode->setData(itemId, Qt::UserRole);
    row << itBarcode;
    row << new QStandardItem(title.isEmpty() ? isbn : title);
    m_borrowModel->appendRow(row);
    ui->le_isbn->clear();
  }
}

void BorrowWidget::on_btn_searchISBN_clicked()
{
  on_le_isbn_returnPressed();
}

void BorrowWidget::on_btn_scanBarcode_clicked()
{
  // 简单模拟扫码：弹出输入框
  bool ok;
  QString barcode = QInputDialog::getText(this, tr("扫码输入"), tr("条码:"), QLineEdit::Normal, QString(), &ok);
  if (!ok || barcode.isEmpty())
    return;
  ui->le_barcode->setText(barcode);
  on_le_barcode_returnPressed();
}

void BorrowWidget::on_btn_confirmBorrow_clicked()
{
  if (m_currentReaderId.isEmpty())
  {
    QMessageBox::warning(this, tr("错误"), tr("请先输入并确认读者证号"));
    return;
  }
  if (m_borrowModel->rowCount() == 0)
  {
    QMessageBox::information(this, tr("提示"), tr("没有要借出的条目"));
    return;
  }
  // 检查 borrow_record 表是否存在
  // 使用事务保证一致性
  QSqlDatabase db = QSqlDatabase::database();
  if (!db.isOpen())
  {
    QMessageBox::warning(this, tr("错误"), tr("数据库未打开"));
    return;
  }
  if (!db.transaction())
  {
    QMessageBox::warning(this, tr("错误"), tr("无法启动事务: %1").arg(db.lastError().text()));
    return;
  }

  // 获取读者类别的借期与当前已借数量及允许最大借书数
  QSqlQuery qinfo;
  QString rid2 = m_currentReaderId;
  rid2.replace("'", "''");
  QString qReader = QString("SELECT r.borrowed_count, rt.borrow_days, rt.max_books, rt.fine_per_day FROM reader r LEFT JOIN reader_type rt ON r.type_id = rt.type_id WHERE r.reader_id = '%1'").arg(rid2);
  int borrowedCount = 0;
  int borrowDays = 30;
  int maxBooks = 0;
  double finePerDay = 0.0;
  if (qinfo.exec(qReader) && qinfo.next())
  {
    borrowedCount = qinfo.value(0).toInt();
    borrowDays = qinfo.value(1).toInt();
    maxBooks = qinfo.value(2).toInt();
    finePerDay = qinfo.value(3).toDouble();
  }
  // 简单校验最大可借数
  if (maxBooks > 0 && borrowedCount + m_borrowModel->rowCount() > maxBooks)
  {
    db.rollback();
    QMessageBox::warning(this, tr("超出借阅限制"), tr("读者最多可借 %1 册，当前已借 %2").arg(maxBooks).arg(borrowedCount));
    return;
  }

  QSqlQuery q2;
  for (int r = 0; r < m_borrowModel->rowCount(); ++r)
  {
    int itemId = m_borrowModel->item(r, 0)->data(Qt::UserRole).toInt();
    if (itemId <= 0)
      continue;
    QString sqlins = QString("INSERT INTO borrow_record (reader_id, item_id, borrow_date, due_date, status) VALUES ('%1', %2, CURDATE(), DATE_ADD(CURDATE(), INTERVAL %3 DAY), 1)").arg(rid2).arg(QString::number(itemId)).arg(QString::number(borrowDays));
    if (!q2.exec(sqlins))
    {
      db.rollback();
      QMessageBox::warning(this, tr("错误"), tr("借阅失败: %1").arg(q2.lastError().text()));
      return;
    }
    // 更新 book_item 状态为已借（2）
    QSqlQuery q3;
    QString sqlu = QString("UPDATE book_item SET status = 2, update_time = NOW() WHERE item_id = %1").arg(QString::number(itemId));
    if (!q3.exec(sqlu))
    {
      db.rollback();
      QMessageBox::warning(this, tr("错误"), tr("更新副本状态失败: %1").arg(q3.lastError().text()));
      return;
    }
    // 增加 reader.borrowed_count
    QSqlQuery q4;
    QString sqlr = QString("UPDATE reader SET borrowed_count = borrowed_count + 1 WHERE reader_id = '%1'").arg(rid2);
    if (!q4.exec(sqlr))
    {
      db.rollback();
      QMessageBox::warning(this, tr("错误"), tr("更新读者借阅统计失败: %1").arg(q4.lastError().text()));
      return;
    }
  }
  if (!db.commit())
  {
    db.rollback();
    QMessageBox::warning(this, tr("错误"), tr("提交事务失败: %1").arg(db.lastError().text()));
    return;
  }

  QMessageBox::information(this, tr("成功"), tr("借阅处理完成"));
  m_borrowModel->removeRows(0, m_borrowModel->rowCount());
  loadReaderInfo(m_currentReaderId);
}

void BorrowWidget::on_btn_clear_clicked()
{
  m_borrowModel->removeRows(0, m_borrowModel->rowCount());
}
