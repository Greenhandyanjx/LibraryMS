#ifndef RETURNWIDGET_H
#define RETURNWIDGET_H

#include <QWidget>
#include <QStandardItemModel>
#include <QSqlQueryModel>

namespace Ui
{
  class ReturnWidget;
}

class ReturnWidget : public QWidget
{
  Q_OBJECT

public:
  explicit ReturnWidget(QWidget *parent = nullptr);
  ~ReturnWidget();

private slots:
  void on_le_barcode_returnPressed();
  void on_btn_scanReturn_clicked();
  void on_btn_confirmReturn_clicked();
  void on_btn_forceReturn_clicked();

private:
  Ui::ReturnWidget *ui;
  QStandardItemModel *m_returnModel = nullptr;
  QSqlQueryModel *m_recordModel = nullptr;
  void checkFineForBarcode(const QString &barcode, double &fineOut);
  void loadReturnRecordsForBarcode(const QString &barcode);
};

#endif // RETURNWIDGET_H
