#ifndef PUBLISHERMANAGERWIDGET_H
#define PUBLISHERMANAGERWIDGET_H

#include <QWidget>
#include <QtSql>

namespace Ui
{
  class PublisherManagerWidget;
}

class PublisherManagerWidget : public QWidget
{
  Q_OBJECT
public:
  explicit PublisherManagerWidget(QWidget *parent = nullptr);
  ~PublisherManagerWidget();

public slots:
  void on_btn_addPublisher_clicked();
  void on_btn_modifyPublisher_clicked();
  void on_btn_deletePublisher_clicked();
  void on_btn_refreshPublisher_clicked();
  void on_le_searchPub_returnPressed();

private:
  Ui::PublisherManagerWidget *ui;
  QSqlTableModel *m_model = nullptr;

  void loadPublishers();
};

#endif // PUBLISHERMANAGERWIDGET_H
