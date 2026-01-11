#ifndef USERMANAGEWIDGET_H
#define USERMANAGEWIDGET_H

#include <QWidget>
#include <QSqlTableModel>

namespace Ui
{
  class UserManageWidget;
}

class UserManageWidget : public QWidget
{
  Q_OBJECT
public:
  explicit UserManageWidget(QWidget *parent = nullptr);
  ~UserManageWidget();

private slots:
  void on_btn_addUser_clicked();
  void on_btn_modifyUser_clicked();
  void on_btn_resetPwd_clicked();
  void on_btn_deleteUser_clicked();

private:
  Ui::UserManageWidget *ui;
  QSqlTableModel *m_model = nullptr;

  QString detectPasswordColumn(QSqlRecord rec) const;
  void loadModel();
};

#endif // USERMANAGEWIDGET_H
