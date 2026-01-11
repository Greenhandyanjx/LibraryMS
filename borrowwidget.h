#ifndef BORROWWIDGET_H
#define BORROWWIDGET_H

#include <QWidget>
#include <QStandardItemModel>
#include <QSqlQueryModel>

namespace Ui
{
  class BorrowWidget;
}

class BorrowWidget : public QWidget
{
  Q_OBJECT
public:
  explicit BorrowWidget(QWidget *parent = nullptr);
  ~BorrowWidget();

private slots:
  void on_le_readerId_returnPressed();
  void on_le_barcode_returnPressed();
  void on_le_isbn_returnPressed();
  void on_btn_scanBarcode_clicked();
  void on_btn_searchISBN_clicked();
  void on_btn_confirmBorrow_clicked();
  void on_btn_clear_clicked();

private:
  Ui::BorrowWidget *ui;
  QStandardItemModel *m_borrowModel = nullptr;
  QSqlQueryModel *m_recordModel = nullptr;
  QString m_currentReaderId;
  void loadReaderInfo(const QString &readerId);
  void loadBorrowRecords(const QString &readerId);
};

#endif // BORROWWIDGET_H
