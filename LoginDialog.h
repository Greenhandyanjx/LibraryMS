#ifndef LOGINDIALOG_H
#define LOGINDIALOG_H

#include <QDialog>

QT_BEGIN_NAMESPACE
namespace Ui
{
    class LoginDialog;
}
QT_END_NAMESPACE

class LoginDialog : public QDialog
{
    Q_OBJECT

public:
    explicit LoginDialog(QWidget *parent = nullptr);
    ~LoginDialog();

    // 获取登录成功的用户名（供主窗口使用）
    QString getLoggedInUsername() const;

private slots:
    void on_btn_login_clicked();                     // 登录按钮
    void on_btn_exit_clicked();                      // 退出按钮
    void on_chk_rememberPwd_stateChanged(int state); // 记住密码勾选变化
    void on_chk_autoLogin_stateChanged(int state);   // 自动登录勾选变化
    void on_lbl_register_linkActivated(const QString &link);

    // 可选：回车直接登录

private:
    Ui::LoginDialog *ui;

    QString loggedInUsername; // 记录成功登录的用户名
    // 使用 ConnectDataBase 单例管理数据库连接（LoginDialog 不再保存 QSqlDatabase 实例）

    // 辅助函数
    bool connectToDatabase(); // 尝试连接数据库（使用 ConnectDataBase 单例）
    bool validateLogin(const QString &username, const QString &password);
    void loadSavedCredentials();               // 加载记住的用户名密码
    void saveCredentials();                    // 保存用户名密码（加密后）
    void clearErrorMessage();                  // 清空错误提示
    void showErrorMessage(const QString &msg); // 显示红色错误信息

    // 简单密码加密示例（实际项目中建议使用更安全的方案）
    QString simpleEncrypt(const QString &str) const;
    QString simpleDecrypt(const QString &str) const;

    // 配置相关（可保存到 ini 文件或注册表）
    bool rememberPassword = false;
    bool autoLogin = false;
};

#endif // LOGINDIALOG_H
