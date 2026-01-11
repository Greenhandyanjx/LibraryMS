#ifndef FINEMANAGEWIDGET_H
#define FINEMANAGEWIDGET_H

#include <QWidget>
#include <QSqlTableModel>

namespace Ui
{
  class FineManageWidget;
}

class FineManageWidget : public QWidget
{
  Q_OBJECT

public:
  explicit FineManageWidget(QWidget *parent = nullptr);
  ~FineManageWidget();

private slots:
  void on_btn_searchFine_clicked();
  void on_btn_payFine_clicked();
  void on_btn_payAll_clicked();

private:
  Ui::FineManageWidget *ui;
  QSqlTableModel *m_model = nullptr;
  void updateTotalLabel();
};

#endif // FINEMANAGEWIDGET_H
