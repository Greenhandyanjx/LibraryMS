#ifndef READERTYPEMANAGERWIDGET_H
#define READERTYPEMANAGERWIDGET_H

#include <QWidget>
#include <QSqlTableModel>

namespace Ui
{
  class ReaderTypeManagerWidget;
}

class ReaderTypeManagerWidget : public QWidget
{
  Q_OBJECT
public:
  explicit ReaderTypeManagerWidget(QWidget *parent = nullptr);
  ~ReaderTypeManagerWidget();

private slots:
  void on_btn_addType_clicked();
  void on_btn_modifyType_clicked();
  void on_btn_deleteType_clicked();

private:
  Ui::ReaderTypeManagerWidget *ui;
  QSqlTableModel *m_model = nullptr;

  void loadModel();
};

#endif // READERTYPEMANAGERWIDGET_H
