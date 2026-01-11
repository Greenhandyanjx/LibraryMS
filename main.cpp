#include "mainwindow.h"
#include "LoginDialog.h"
#include "connectdatabase.h"
#include <QApplication>
#include <QDebug>

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);
    auto db = ConnectDataBase::GetInstance();
    if (!db->OpenDataBase())
    {
        qDebug() << "Database connection failed.";
        return EXIT_FAILURE;
    }
    qDebug() << "Database connected successfully.";

    // 设置应用程序信息（可选，用于 QSettings 等）
    QCoreApplication::setOrganizationName("YourName");
    QCoreApplication::setOrganizationDomain("example.com");
    QCoreApplication::setApplicationName("LibrarySystem");

    // 先显示登录对话框
    LoginDialog loginDlg;
    if (loginDlg.exec() == QDialog::Accepted) {
        // 登录成功，显示主窗口
        MainWindow w;
        // 可以把登录用户名传给主窗口（可选）
        // w.setUserName(loginDlg.getLoggedInUsername());
        w.show();
        return a.exec();
    }

    // 登录取消或失败，直接退出
    return 0;
}
