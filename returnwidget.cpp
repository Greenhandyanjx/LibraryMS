#include "returnwidget.h"
#include "ui_ReturnWidget.h"
#include "connectdatabase.h"
#include <QSqlQuery>
#include <QSqlError>
#include <QMessageBox>
#include <QInputDialog>
#include <QDebug>
#include <QSqlDatabase>
#include <QDateTime>

ReturnWidget::ReturnWidget(QWidget *parent) : QWidget(parent), ui(new Ui::ReturnWidget)
{
  ui->setupUi(this);
  m_returnModel = new QStandardItemModel(this);
  m_recordModel = new QSqlQueryModel(this);
  m_returnModel->setHorizontalHeaderLabels({tr("条码"), tr("书名/ISBN"), tr("应罚款")});
  ui->tableView_returnList->setModel(m_returnModel);
  if (ui->tableView_returnRecords)
    ui->tableView_returnRecords->setModel(m_recordModel);

  // 使用 uic 自动连接 on_... 槽

  if (!ConnectDataBase::GetInstance()->OpenDataBase())
    qWarning() << "ReturnWidget: DB not open";
  ui->tableView_returnList->setAlternatingRowColors(true);
  ui->tableView_returnList->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
  ui->tableView_returnList->setSelectionBehavior(QAbstractItemView::SelectRows);
  ui->tableView_returnList->setEditTriggers(QAbstractItemView::NoEditTriggers);

  // 支持双击移除待归还项
  connect(ui->tableView_returnList, &QTableView::doubleClicked, this, [this](const QModelIndex &index){
      if (index.isValid()) {
          m_returnModel->removeRow(index.row());
          // 重新计算罚款合计
          double total = 0.0;
          for (int i = 0; i < m_returnModel->rowCount(); ++i) {
              total += m_returnModel->item(i, 2)->text().toDouble();
          }
          ui->lbl_fineInfo->setText(tr("预计罚款合计：%1 元").arg(total, 0, 'f', 2));
      }
  });

  // 确认归还按钮快捷键 F5
  ui->btn_confirmReturn->setShortcut(QKeySequence(Qt::Key_F5));
}

ReturnWidget::~ReturnWidget() { delete ui; }

void ReturnWidget::checkFineForBarcode(const QString &barcode, double &fineOut)
{
  fineOut = 0.0;
  QString bc = barcode;
  bc.replace("'", "''");
  QSqlQuery q;
  // 查找未还的借阅记录并获取 due_date 与读者类别罚款标准（基于 item_id）
  QString sql = QString("SELECT br.borrow_id, br.due_date, r.reader_id, rt.fine_per_day FROM borrow_record br JOIN book_item bi ON br.item_id = bi.item_id JOIN reader r ON br.reader_id = r.reader_id LEFT JOIN reader_type rt ON r.type_id = rt.type_id WHERE bi.barcode = '%1' AND (br.return_date IS NULL) ORDER BY br.borrow_date DESC LIMIT 1").arg(bc);
  if (!q.exec(sql))
  {
    qWarning() << q.lastError().text();
    return;
  }
  if (!q.next())
    return; // 没有未还记录
  QDate due = q.value(1).toDate();
  double finePerDay = q.value(3).toDouble();
  if (!due.isValid())
    return;
  QDate today = QDate::currentDate();
  qint64 days = due.daysTo(today);
  if (days > 0)
  {
    fineOut = days * (finePerDay > 0 ? finePerDay : 1.0);
  }
}

void ReturnWidget::on_le_barcode_returnPressed()
{
  QString barcode = ui->le_barcode->text().trimmed();
  if (barcode.isEmpty())
    return;
  QString b = barcode;
  b.replace("'", "''");
  QSqlQuery q;
  QString sql = QString("SELECT b.title, bi.isbn, bi.status FROM book_item bi LEFT JOIN book b ON bi.isbn = b.isbn WHERE bi.barcode = '%1'").arg(b);
  if (!q.exec(sql))
  {
    QMessageBox::warning(this, tr("错误"), q.lastError().text());
    return;
  }
  if (q.next())
  {
    QString title = q.value(0).toString();
    QString isbn = q.value(1).toString();
    double fine = 0.0;
    checkFineForBarcode(barcode, fine);
    QList<QStandardItem *> row;
    // store item_id for later updates
    // re-query to get item_id
    QSqlQuery qi;
    QString qit = QString("SELECT item_id FROM book_item WHERE barcode = '%1'").arg(b);
    int itemId = -1;
    if (qi.exec(qit) && qi.next())
      itemId = qi.value(0).toInt();
    QStandardItem *itBarcode = new QStandardItem(barcode);
    itBarcode->setData(itemId, Qt::UserRole);
    row << itBarcode;
    row << new QStandardItem(title.isEmpty() ? isbn : title);
    row << new QStandardItem(QString::number(fine, 'f', 2));
    m_returnModel->appendRow(row);
    ui->le_barcode->clear();
    ui->lbl_fineInfo->setText(tr("罚款合计: %1").arg(QString::number([&]
                                                                     { double s=0; for(int r=0;r<m_returnModel->rowCount();++r) s+=m_returnModel->item(r,2)->text().toDouble(); return s; }(), 'f', 2)));
    // 同时加载并显示该条码在 borrow_record 表中的记录
    loadReturnRecordsForBarcode(barcode);
  }
  else
  {
    QMessageBox::warning(this, tr("未找到"), tr("条码 %1 未找到").arg(barcode));
  }
}

void ReturnWidget::on_btn_scanReturn_clicked()
{
  bool ok;
  QString barcode = QInputDialog::getText(this, tr("扫码输入"), tr("条码:"), QLineEdit::Normal, QString(), &ok);
  if (!ok || barcode.isEmpty())
    return;
  ui->le_barcode->setText(barcode);
  on_le_barcode_returnPressed();
}

void ReturnWidget::on_btn_confirmReturn_clicked()
{
  if (m_returnModel->rowCount() == 0)
  {
    QMessageBox::information(this, tr("提示"), tr("没有要归还的条目"));
    return;
  }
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

  for (int r = 0; r < m_returnModel->rowCount(); ++r)
  {
    QString barcode = m_returnModel->item(r, 0)->text();
    int itemId = m_returnModel->item(r, 0)->data(Qt::UserRole).toInt();
    if (itemId <= 0)
      continue;
    // 查找未还的借阅记录
    QSqlQuery qSel;
    QString sqlSel = QString("SELECT borrow_id, reader_id, due_date FROM borrow_record WHERE item_id = %1 AND return_date IS NULL ORDER BY borrow_date DESC LIMIT 1").arg(QString::number(itemId));
    if (!qSel.exec(sqlSel))
    {
      db.rollback();
      QMessageBox::warning(this, tr("错误"), tr("查询借阅记录失败: %1").arg(qSel.lastError().text()));
      return;
    }
    if (!qSel.next())
    {
      // 没有未还记录，跳过但继续处理下一个
      continue;
    }
    int borrowId = qSel.value(0).toInt();
    QString readerId = qSel.value(1).toString();
    QDate due = qSel.value(2).toDate();
    QDate today = QDate::currentDate();
    qint64 days = due.daysTo(today);
    double fineAmount = 0.0;
    if (days > 0)
    {
      // 获取罚款标准
      QSqlQuery qf;
      QString qfSql = QString("SELECT rt.fine_per_day FROM borrow_record br JOIN reader r ON br.reader_id = r.reader_id LEFT JOIN reader_type rt ON r.type_id = rt.type_id WHERE br.borrow_id = %1 LIMIT 1").arg(QString::number(borrowId));
      if (qf.exec(qfSql) && qf.next())
        fineAmount = days * (qf.value(0).toDouble() > 0 ? qf.value(0).toDouble() : 1.0);
      else
        fineAmount = days * 1.0;
    }

    // 更新 borrow_record: return_date 和 status（2=正常归还,3=超期归还）
    QSqlQuery qUp;
    int newStatus = (days > 0) ? 3 : 2;
    QString sqlUpdate = QString("UPDATE borrow_record SET return_date = CURDATE(), status = %1 WHERE borrow_id = %2 AND return_date IS NULL").arg(QString::number(newStatus)).arg(QString::number(borrowId));
    if (!qUp.exec(sqlUpdate))
    {
      db.rollback();
      QMessageBox::warning(this, tr("错误"), tr("更新借阅记录失败: %1").arg(qUp.lastError().text()));
      return;
    }

    // 若有罚款，插入 fine_record 并更新 reader.fine_amount
    if (fineAmount > 0.0)
    {
      QSqlQuery qIns;
      QString sqlFine = QString("INSERT INTO fine_record (reader_id, borrow_id, fine_type, amount, paid_amount) VALUES ('%1', %2, 1, %3, 0)").arg(readerId).arg(QString::number(borrowId)).arg(QString::number(fineAmount, 'f', 2));
      if (!qIns.exec(sqlFine))
      {
        db.rollback();
        QMessageBox::warning(this, tr("错误"), tr("插入罚款记录失败: %1").arg(qIns.lastError().text()));
        return;
      }
      QSqlQuery qUpdReader;
      QString sqlUpdReader = QString("UPDATE reader SET fine_amount = fine_amount + %1 WHERE reader_id = '%2'").arg(QString::number(fineAmount, 'f', 2)).arg(readerId);
      if (!qUpdReader.exec(sqlUpdReader))
      {
        db.rollback();
        QMessageBox::warning(this, tr("错误"), tr("更新读者罚款统计失败: %1").arg(qUpdReader.lastError().text()));
        return;
      }
    }

    // 更新书目副本状态为在馆(1)
    QSqlQuery q3;
    QString sql3 = QString("UPDATE book_item SET status = 1, update_time = NOW() WHERE item_id = %1").arg(QString::number(itemId));
    if (!q3.exec(sql3))
    {
      db.rollback();
      QMessageBox::warning(this, tr("错误"), tr("更新副本状态失败: %1").arg(q3.lastError().text()));
      return;
    }

    // 减少 reader.borrowed_count
    QSqlQuery qDec;
    QString sqlDec = QString("UPDATE reader SET borrowed_count = GREATEST(borrowed_count - 1, 0) WHERE reader_id = '%1'").arg(readerId);
    if (!qDec.exec(sqlDec))
    {
      db.rollback();
      QMessageBox::warning(this, tr("错误"), tr("更新读者借阅统计失败: %1").arg(qDec.lastError().text()));
      return;
    }
  }
  if (!db.commit())
  {
    db.rollback();
    QMessageBox::warning(this, tr("错误"), tr("提交事务失败: %1").arg(db.lastError().text()));
    return;
  }
  QMessageBox::information(this, tr("成功"), tr("归还处理完成"));
  m_returnModel->removeRows(0, m_returnModel->rowCount());
  ui->lbl_fineInfo->setText(tr("罚款合计: 0.00"));
}

void ReturnWidget::loadReturnRecordsForBarcode(const QString &barcode)
{
  if (!m_recordModel)
    return;
  QString bc = barcode;
  bc.replace("'", "''");
  QString sql = QString("SELECT br.borrow_id, br.reader_id, br.item_id, bi.barcode, b.title, br.borrow_date, br.due_date, br.return_date, br.status, br.operator FROM borrow_record br LEFT JOIN book_item bi ON br.item_id = bi.item_id LEFT JOIN book b ON bi.isbn = b.isbn WHERE bi.barcode = '%1' ORDER BY br.borrow_date DESC").arg(bc);
  m_recordModel->setQuery(sql);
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
  if (ui->tableView_returnRecords)
    ui->tableView_returnRecords->resizeColumnsToContents();
}

void ReturnWidget::on_btn_forceReturn_clicked()
{
  // 与确认归还相同，但不检查借阅记录存在性
  on_btn_confirmReturn_clicked();
}
