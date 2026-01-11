#include "bookinfomanagerwidget.h"
#include "ui_BookInfoManagerWidget.h"
#include "connectdatabase.h"

#include <QSqlTableModel>
#include <QMessageBox>
#include <QFormLayout>
#include <QDialogButtonBox>
#include <QLineEdit>
#include <QDebug>

BookInfoManagerWidget::BookInfoManagerWidget(QWidget *parent)
    : QWidget(parent), ui(new Ui::BookInfoManagerWidget)
{
  ui->setupUi(this);

  ConnectDataBase *db = ConnectDataBase::GetInstance();
  if (!db || !db->OpenDataBase())
  {
    qWarning() << "BookInfoManagerWidget: 数据库未打开";
  }

  m_model = new QSqlTableModel(this);
  m_model->setTable("book");
  m_model->setEditStrategy(QSqlTableModel::OnManualSubmit);

  ui->tableView_books->setModel(m_model);
  ui->tableView_books->setSelectionBehavior(QAbstractItemView::SelectRows);
  ui->tableView_books->setSelectionMode(QAbstractItemView::SingleSelection);
  ui->tableView_books->setEditTriggers(QAbstractItemView::NoEditTriggers);

  // 使用 uic 自动连接 on_... 槽，避免重复触发

  loadBooks();
}

BookInfoManagerWidget::~BookInfoManagerWidget()
{
  delete ui;
}

void BookInfoManagerWidget::loadBooks()
{
  QString filter;
  QString isbn = ui->le_searchISBN->text().trimmed();
  QString title = ui->le_searchTitle->text().trimmed();
  if (!isbn.isEmpty())
  {
    filter += QString("isbn LIKE '%%1%'").arg(isbn);
  }
  if (!title.isEmpty())
  {
    if (!filter.isEmpty())
      filter += " AND ";
    filter += QString("title LIKE '%%1%'").arg(title);
  }

  m_model->setFilter(filter);
  m_model->select();

  m_model->setHeaderData(0, Qt::Horizontal, tr("ISBN"));
  m_model->setHeaderData(1, Qt::Horizontal, tr("书名"));
  m_model->setHeaderData(2, Qt::Horizontal, tr("作者"));
  m_model->setHeaderData(3, Qt::Horizontal, tr("出版社ID"));
  m_model->setHeaderData(4, Qt::Horizontal, tr("出版年"));
}

void BookInfoManagerWidget::on_btn_refreshBooks_clicked()
{
  loadBooks();
}

void BookInfoManagerWidget::on_le_searchISBN_returnPressed()
{
  loadBooks();
}

void BookInfoManagerWidget::on_le_searchTitle_returnPressed()
{
  loadBooks();
}

void BookInfoManagerWidget::on_btn_addBook_clicked()
{
  QDialog dlg(this);
  dlg.setWindowTitle(tr("添加图书"));
  QFormLayout form(&dlg);
  QLineEdit le_isbn(&dlg), le_title(&dlg), le_author(&dlg), le_pubid(&dlg), le_year(&dlg);
  form.addRow(tr("ISBN:"), &le_isbn);
  form.addRow(tr("书名:"), &le_title);
  form.addRow(tr("作者:"), &le_author);
  form.addRow(tr("出版社ID:"), &le_pubid);
  form.addRow(tr("出版年:"), &le_year);
  QDialogButtonBox bb(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dlg);
  form.addWidget(&bb);
  connect(&bb, &QDialogButtonBox::accepted, &dlg, &QDialog::accept);
  connect(&bb, &QDialogButtonBox::rejected, &dlg, &QDialog::reject);

  if (dlg.exec() != QDialog::Accepted)
    return;

  QString isbn = le_isbn.text().trimmed();
  QString title = le_title.text().trimmed();
  if (isbn.isEmpty() || title.isEmpty())
  {
    QMessageBox::warning(this, tr("提示"), tr("ISBN 和书名不能为空"));
    return;
  }

  QSqlQuery q;
  QString sisbn = isbn;
  sisbn.replace("'", "''");
  QString stitle = title;
  stitle.replace("'", "''");
  QString sauthor = le_author.text().trimmed();
  sauthor.replace("'", "''");
  int spubid = le_pubid.text().trimmed().toInt();
  int syear = le_year.text().trimmed().toInt();
  // 验证 publisher_id 是否存在，避免外键失败
  QSqlQuery qcheck;
  qcheck.prepare("SELECT COUNT(*) FROM publisher WHERE pub_id = ?");
  qcheck.addBindValue(spubid);
  if (!qcheck.exec() || !qcheck.next() || qcheck.value(0).toInt() == 0)
  {
    QMessageBox::warning(this, tr("提示"), tr("出版社 ID 不存在，请先添加出版社或使用有效的出版社 ID"));
    return;
  }
  QString sql = QString("INSERT INTO book (isbn, title, author, publisher_id, publish_year) VALUES ('%1', '%2', '%3', %4, %5)")
                    .arg(sisbn, stitle, sauthor, QString::number(spubid), QString::number(syear));
  if (!q.exec(sql))
    QMessageBox::critical(this, tr("错误"), q.lastError().text());
  else
    loadBooks();
}

void BookInfoManagerWidget::on_btn_modifyBook_clicked()
{
  QModelIndex idx = ui->tableView_books->currentIndex();
  if (!idx.isValid())
  {
    QMessageBox::information(this, tr("提示"), tr("请先选择一行记录"));
    return;
  }
  int row = idx.row();
  QString isbn = m_model->data(m_model->index(row, 0)).toString();
  QString title = m_model->data(m_model->index(row, 1)).toString();
  QString author = m_model->data(m_model->index(row, 2)).toString();
  int pubid = m_model->data(m_model->index(row, 3)).toInt();
  int year = m_model->data(m_model->index(row, 4)).toInt();

  QDialog dlg(this);
  dlg.setWindowTitle(tr("修改图书"));
  QFormLayout form(&dlg);
  QLineEdit le_isbn(isbn, &dlg);
  le_isbn.setReadOnly(true);
  QLineEdit le_title(title, &dlg), le_author(author, &dlg), le_pubid(QString::number(pubid), &dlg), le_year(QString::number(year), &dlg);
  form.addRow(tr("ISBN:"), &le_isbn);
  form.addRow(tr("书名:"), &le_title);
  form.addRow(tr("作者:"), &le_author);
  form.addRow(tr("出版社ID:"), &le_pubid);
  form.addRow(tr("出版年:"), &le_year);
  QDialogButtonBox bb(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dlg);
  form.addWidget(&bb);
  connect(&bb, &QDialogButtonBox::accepted, &dlg, &QDialog::accept);
  connect(&bb, &QDialogButtonBox::rejected, &dlg, &QDialog::reject);

  if (dlg.exec() != QDialog::Accepted)
    return;

  QSqlQuery q;
  QString stitle2 = le_title.text().trimmed();
  stitle2.replace("'", "''");
  QString sauthor2 = le_author.text().trimmed();
  sauthor2.replace("'", "''");
  int spubid2 = le_pubid.text().trimmed().toInt();
  int syear2 = le_year.text().trimmed().toInt();
  QString sisbn2 = isbn;
  sisbn2.replace("'", "''");
  QString sql = QString("UPDATE book SET title = '%1', author = '%2', publisher_id = %3, publish_year = %4, update_time = NOW() WHERE isbn = '%5'")
                    .arg(stitle2, sauthor2, QString::number(spubid2), QString::number(syear2), sisbn2);
  if (!q.exec(sql))
    QMessageBox::critical(this, tr("错误"), q.lastError().text());
  else
    loadBooks();
}

void BookInfoManagerWidget::on_btn_deleteBook_clicked()
{
  QModelIndex idx = ui->tableView_books->currentIndex();
  if (!idx.isValid())
  {
    QMessageBox::information(this, tr("提示"), tr("请先选择一行记录"));
    return;
  }
  int row = idx.row();
  QString isbn = m_model->data(m_model->index(row, 0)).toString();
  if (QMessageBox::question(this, tr("确认删除"), tr("确定删除图书 %1 ?").arg(isbn)) != QMessageBox::Yes)
    return;
  QSqlQuery q;
  QString sdel = isbn;
  sdel.replace("'", "''");
  QString sql = QString("DELETE FROM book WHERE isbn = '%1'").arg(sdel);
  if (!q.exec(sql))
    QMessageBox::critical(this, tr("错误"), q.lastError().text());
  else
    loadBooks();
}
