#ifndef BOOKITEMMANAGERWIDGET_H
#define BOOKITEMMANAGERWIDGET_H

#include <QWidget>
#include <QSqlTableModel>

namespace Ui
{
  class BookItemManagerWidget;
}

class BookItemManagerWidget : public QWidget
{
  Q_OBJECT

public:
  explicit BookItemManagerWidget(QWidget *parent = nullptr);
  ~BookItemManagerWidget();
  // 对外刷新接口，供 MainWindow 切换页面时调用
public slots:
  void refreshItems();

private slots:
  void on_comboBox_ISBN_currentIndexChanged(int index);
  void on_btn_refreshItems_clicked();
  void on_btn_addItem_clicked();
  void on_btn_modifyItem_clicked();
  void on_btn_deleteItem_clicked();
  void on_btn_batchAddItems_clicked();

private:
  Ui::BookItemManagerWidget *ui;
  QSqlTableModel *m_model = nullptr;
  void loadISBNs();
  void loadItems();
};

#endif // BOOKITEMMANAGERWIDGET_H
