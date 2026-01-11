#include "LoginDialog.h"
#include "ui_LoginDialog.h"

#include "connectdatabase.h"

#include <QMessageBox>
#include <QSettings>
#include <QCryptographicHash>
#include <QSqlQuery>
#include <QSqlError>
#include <QDebug>
#include <QFormLayout>
#include <QDialogButtonBox>
#include <QLineEdit>
#include <QLabel>

LoginDialog::LoginDialog(QWidget *parent)
    : QDialog(parent), ui(new Ui::LoginDialog)
{
    ui->setupUi(this);

    // 窗口居中、固定大小
    setWindowFlags(windowFlags() & ~Qt::WindowContextHelpButtonHint);
    setFixedSize(420, 320);

    // 初始化数据库连接（这里只是示例，实际项目建议使用全局数据库管理类）
    if (!connectToDatabase())
    {
        QMessageBox::critical(this, "错误", "无法连接到数据库！");
        close();
        return;
    }

    // 加载保存的凭证
    loadSavedCredentials();

    // 回车焦点顺序
    setTabOrder(ui->le_username, ui->le_password);
    setTabOrder(ui->le_password, ui->btn_login);

    // 密码框回车直接触发登录
    connect(ui->le_password, &QLineEdit::returnPressed, this, &LoginDialog::on_btn_login_clicked);

    // 注册标签点击
    ui->lbl_register->setOpenExternalLinks(false);
    connect(ui->lbl_register, &QLabel::linkActivated, this, &LoginDialog::on_lbl_register_linkActivated);
}

LoginDialog::~LoginDialog()
{
    delete ui;
}

bool LoginDialog::connectToDatabase()
{
    // 使用 ConnectDataBase 单例初始化并打开数据库连接
    ConnectDataBase *dbInst = ConnectDataBase::GetInstance();
    if (!dbInst)
    {
        qDebug() << "无法获取 ConnectDataBase 实例";
        return false;
    }
    if (!dbInst->OpenDataBase())
    {
        qDebug() << "数据库连接失败（通过 ConnectDataBase）";
        return false;
    }
    return true;
}

bool LoginDialog::validateLogin(const QString &username, const QString &password)
{
    QSqlQuery query; // 使用默认连接，由 ConnectDataBase 管理
    // 实际项目中应该使用加盐+bcrypt等更安全的哈希方式
    // 这里仅为教学演示，使用 SHA256 作为简单示例
    QString hashedPwd = QCryptographicHash::hash(password.toUtf8(), QCryptographicHash::Sha256).toHex();

    QString u = username;
    u.replace("'", "''");
    QString h = hashedPwd;
    h.replace("'", "''");
    QString sql = QString("SELECT username FROM sys_user WHERE username = '%1' AND password_hash = '%2' AND status = 1").arg(u, h);

    if (!query.exec(sql) || !query.next())
    {
        return false;
    }

    loggedInUsername = username;
    return true;
}

void LoginDialog::on_btn_login_clicked()
{
    clearErrorMessage();

    QString username = ui->le_username->text().trimmed();
    QString password = ui->le_password->text();

    if (username.isEmpty() || password.isEmpty())
    {
        showErrorMessage("用户名和密码不能为空！");
        return;
    }

    if (validateLogin(username, password))
    {
        // 登录成功
        saveCredentials(); // 保存记住的密码（如果勾选了）
        accept();          // 关闭对话框，返回 Accepted
    }
    else
    {
        showErrorMessage("用户名或密码错误！");
        ui->le_password->selectAll();
        ui->le_password->setFocus();
    }
}

void LoginDialog::on_btn_exit_clicked()
{
    reject();
}

void LoginDialog::loadSavedCredentials()
{
    QSettings settings("LibrarySystem", "Login");

    rememberPassword = settings.value("rememberPassword", false).toBool();
    autoLogin = settings.value("autoLogin", false).toBool();

    ui->chk_rememberPwd->setChecked(rememberPassword);
    ui->chk_autoLogin->setChecked(autoLogin);

    if (rememberPassword)
    {
        QString savedUser = settings.value("username").toString();
        QString savedPwdEncrypted = settings.value("password").toString();

        if (!savedUser.isEmpty())
        {
            ui->le_username->setText(savedUser);
            if (!savedPwdEncrypted.isEmpty())
            {
                ui->le_password->setText(simpleDecrypt(savedPwdEncrypted));
            }
        }
    }

    // 如果勾选了自动登录，且有凭证 → 直接尝试登录
    if (autoLogin && !ui->le_username->text().isEmpty() && !ui->le_password->text().isEmpty())
    {
        on_btn_login_clicked();
    }
}

void LoginDialog::saveCredentials()
{
    QSettings settings("LibrarySystem", "Login");

    settings.setValue("rememberPassword", ui->chk_rememberPwd->isChecked());
    settings.setValue("autoLogin", ui->chk_autoLogin->isChecked());

    if (ui->chk_rememberPwd->isChecked())
    {
        settings.setValue("username", ui->le_username->text());
        settings.setValue("password", simpleEncrypt(ui->le_password->text()));
    }
    else
    {
        // 不记住就清空
        settings.remove("username");
        settings.remove("password");
    }
}

QString LoginDialog::simpleEncrypt(const QString &str) const
{
    // 非常简单的 base64 + 简单混淆，仅为演示
    // 实际项目请使用 QAESEncryption / openssl / sodium 等安全加密方案
    QByteArray data = str.toUtf8();
    return QString::fromLatin1(data.toBase64());
}

QString LoginDialog::simpleDecrypt(const QString &str) const
{
    QByteArray data = QByteArray::fromBase64(str.toLatin1());
    return QString::fromUtf8(data);
}

void LoginDialog::showErrorMessage(const QString &msg)
{
    ui->lbl_errorMessage->setText(msg);
}

void LoginDialog::clearErrorMessage()
{
    ui->lbl_errorMessage->setText("");
}

QString LoginDialog::getLoggedInUsername() const
{
    return loggedInUsername;
}

void LoginDialog::on_chk_rememberPwd_stateChanged(int state)
{
    // 可在此处做一些提示或联动逻辑
}

void LoginDialog::on_chk_autoLogin_stateChanged(int state)
{
    if (state == Qt::Checked)
    {
        ui->chk_rememberPwd->setChecked(true); // 自动登录通常要求记住密码
    }
}

void LoginDialog::on_lbl_register_linkActivated(const QString &link)
{
    Q_UNUSED(link);

    QDialog dlg(this);
    dlg.setWindowTitle(tr("注册新账号"));

    QFormLayout form(&dlg);

    QLineEdit *le_user = new QLineEdit(&dlg);
    QLineEdit *le_pwd = new QLineEdit(&dlg);
    QLineEdit *le_pwd2 = new QLineEdit(&dlg);
    QLineEdit *le_real = new QLineEdit(&dlg);

    le_pwd->setEchoMode(QLineEdit::Password);
    le_pwd2->setEchoMode(QLineEdit::Password);

    QSqlDatabase db = QSqlDatabase::database(); // 或你的单例 getDatabase()
    qDebug() << "当前数据库连接名:" << db.connectionName();
    qDebug() << "当前数据库名:" << db.databaseName();
    qDebug() << "当前主机:" << db.hostName();
    qDebug() << "当前用户:" << db.userName();
    QSqlQuery qc1(db);
    if (qc1.exec("DESCRIBE sys_user"))
    {
        qDebug() << "sys_user 表结构:";
        while (qc1.next())
        {
            qDebug() << qc1.value("Field").toString()
                     << "类型:" << qc1.value("Type").toString()
                     << "可空:" << qc1.value("Null").toString();
        }
    }
    else
    {
        qDebug() << "无法获取表结构:" << qc1.lastError().text();
    }

    form.addRow(tr("用户名:"), le_user);
    form.addRow(tr("密码:"), le_pwd);
    form.addRow(tr("确认密码:"), le_pwd2);
    form.addRow(tr("真实姓名:"), le_real);

    QDialogButtonBox bb(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dlg);
    form.addWidget(&bb);

    connect(&bb, &QDialogButtonBox::accepted, &dlg, &QDialog::accept);
    connect(&bb, &QDialogButtonBox::rejected, &dlg, &QDialog::reject);

    if (dlg.exec() != QDialog::Accepted)
        return;

    QString username = le_user->text().trimmed();
    QString pwd = le_pwd->text();
    QString pwd2 = le_pwd2->text();
    QString realname = le_real->text().trimmed();

    if (username.isEmpty() || pwd.isEmpty() || pwd2.isEmpty())
    {
        QMessageBox::warning(this, tr("提示"), tr("请输入用户名和密码"));
        return;
    }

    if (pwd != pwd2)
    {
        QMessageBox::warning(this, tr("提示"), tr("两次输入的密码不一致"));
        return;
    }

    // 检查用户名是否存在并插入（使用默认连接，由 ConnectDataBase 管理）
    QSqlQuery check;
    QString u2 = username;
    u2.replace("'", "''");
    QString sqlc = QString("SELECT COUNT(*) FROM sys_user WHERE username = '%1'").arg(u2);
    if (!check.exec(sqlc))
    {
        QMessageBox::critical(this, tr("错误"), check.lastError().text());
        return;
    }
    if (check.next() && check.value(0).toInt() > 0)
    {
        QMessageBox::warning(this, tr("提示"), tr("用户名已存在，请更换用户名"));
        return;
    }

    // 计算密码哈希
    QString hash = QString::fromUtf8(QCryptographicHash::hash(pwd.toUtf8(), QCryptographicHash::Sha256).toHex());
    if (!QSqlDatabase::database().isOpen())
    {
        QMessageBox::critical(this, "DB Error", "数据库未打开");
        return;
    }
    QSqlQuery ins;
    // 动态识别 sys_user 中的列名，兼容多种命名（password_hash/passwordhash/password，real_name/realname/realName）
    QString passCol = "password_hash";
    QString realCol = "real_name";
    QSqlQuery qc;
    if (qc.exec("SELECT * FROM sys_user LIMIT 1"))
    {
        QSqlRecord rec = qc.record();
        if (rec.indexOf("password_hash") != -1)
            passCol = "password_hash";
        else if (rec.indexOf("passwordhash") != -1)
            passCol = "passwordhash";
        else if (rec.indexOf("password") != -1)
            passCol = "password";

        if (rec.indexOf("real_name") != -1)
            realCol = "real_name";
        else if (rec.indexOf("realname") != -1)
            realCol = "realname";
        else if (rec.indexOf("realName") != -1)
            realCol = "realName";
        else if (rec.indexOf("name") != -1)
            realCol = "name";
    }

    QString u3 = username;
    u3.replace("'", "''");
    QString h2 = hash;
    h2.replace("'", "''");
    QString r = realname;
    r.replace("'", "''");
    // 使用动态列名构造 INSERT，确保字符串被单引号包裹
    QString sqlins = QString("INSERT INTO sys_user (username, %1, %2, role, status, create_time) VALUES ('%3', '%4', '%5', 'operator', 1, NOW())")
                         .arg(passCol)
                         .arg(realCol)
                         .arg(u3)
                         .arg(h2)
                         .arg(r);
    if (!ins.exec(sqlins))
    {
        QMessageBox::critical(this, tr("错误"),
                              tr("注册失败：%1").arg(ins.lastError().text()));
        return;
    }

    QMessageBox::information(this, tr("成功"), tr("注册成功，您现在可以使用新账号登录"));
}
