#ifndef FINEDETAILDIALOG_H
#define FINEDETAILDIALOG_H

#include <QDialog>
#include <QSqlTableModel>

namespace Ui
{
  class FineDetailDialog;
}

class FineDetailDialog : public QDialog
{
  Q_OBJECT

public:
  explicit FineDetailDialog(QWidget *parent = nullptr);
  ~FineDetailDialog();
  void loadForReader(const QString &readerId);
  void loadForBorrow(int borrowId);

private:
  Ui::FineDetailDialog *ui;
  QSqlTableModel *m_model = nullptr;
};

#endif // FINEDETAILDIALOG_H
