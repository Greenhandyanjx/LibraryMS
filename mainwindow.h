#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>

QT_BEGIN_NAMESPACE
namespace Ui
{
    class MainWindow;
}
QT_END_NAMESPACE

class ReaderManagerWidget;
class BookInfoManagerWidget;
class BookItemManagerWidget;
class PublisherManagerWidget;
class BorrowWidget;
class ReturnWidget;
class FineManageWidget;
class FineDetailDialog;
class ReaderTypeManagerWidget;

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

    // 可选：设置登录用户名，显示在状态栏或标题上
    // void setUserName(const QString &username);

private slots:
    // 菜单/工具栏动作（根据你的设计添加）
    void on_actionReaderManager_triggered();
    void on_actionBookManager_triggered();
    void on_actionBookItem_triggered();
    void on_actionPublisher_triggered();
    void on_actionReaderType_triggered();
    void on_actionBorrow_triggered();
    void on_actionReturn_triggered();
    void on_actionFinePay_triggered();
    void on_actionFineQuery_triggered();
    void on_actionExit_triggered();

private:
    Ui::MainWindow *ui;

    ReaderManagerWidget *m_readerWidget = nullptr;
    BookInfoManagerWidget *m_bookInfoWidget = nullptr;
    BookItemManagerWidget *m_bookItemWidget = nullptr;
    PublisherManagerWidget *m_publisherWidget = nullptr;
    BorrowWidget *m_borrowWidget = nullptr;
    ReturnWidget *m_returnWidget = nullptr;
    FineManageWidget *m_fineWidget = nullptr;
    FineDetailDialog *m_fineDetailDialog = nullptr;
    ReaderTypeManagerWidget *m_readerTypeWidget = nullptr;

    // 可选：保存当前登录用户信息
    // QString currentUser;
};

#endif // MAINWINDOW_H
