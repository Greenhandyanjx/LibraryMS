#ifndef BOOKINFOMANAGERWIDGET_H
#define BOOKINFOMANAGERWIDGET_H

#include <QWidget>
#include <QtSql>

namespace Ui
{
  class BookInfoManagerWidget;
}

class BookInfoManagerWidget : public QWidget
{
  Q_OBJECT
public:
  explicit BookInfoManagerWidget(QWidget *parent = nullptr);
  ~BookInfoManagerWidget();

public slots:
  void on_btn_addBook_clicked();
  void on_btn_modifyBook_clicked();
  void on_btn_deleteBook_clicked();
  void on_btn_refreshBooks_clicked();
  void on_le_searchISBN_returnPressed();
  void on_le_searchTitle_returnPressed();

private:
  Ui::BookInfoManagerWidget *ui;
  QSqlTableModel *m_model = nullptr;

  void loadBooks();
};

#endif // BOOKINFOMANAGERWIDGET_H
