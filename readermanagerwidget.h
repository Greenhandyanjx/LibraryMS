#ifndef READERMANAGERWIDGET_H
#define READERMANAGERWIDGET_H

#include <QWidget>
#include <QtSql>
#include "connectdatabase.h"
namespace Ui
{
    class ReaderManagerWidget;
}

class ReaderManagerWidget : public QWidget
{
    Q_OBJECT
public:
    explicit ReaderManagerWidget(QWidget *parent = nullptr);
    ~ReaderManagerWidget();

signals:
public slots:
    void on_btn_addReader_clicked();
    void on_btn_modifyReader_clicked();
    void on_btn_deleteReader_clicked();
    void on_btn_refreshReader_clicked();
    void on_le_searchReader_returnPressed();
    void on_comboBox_readerType_currentIndexChanged(int index);

private:
    Ui::ReaderManagerWidget *ui;
    QSqlTableModel *m_model = nullptr;

    void loadReaderTypes();
    void loadReaders();
};

#endif // READERMANAGERWIDGET_H
