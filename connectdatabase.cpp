#include "connectdatabase.h"
#include <iostream>

ConnectDataBase *ConnectDataBase::m_Instance = nullptr;
// std::mutex ConnectDataBase::m_Mutex;

ConnectDataBase *ConnectDataBase::GetInstance()
{
    if (m_Instance == nullptr)
    {
        // std::lock_guard<std::mutex> lock(m_Mutex); // 确保多线程安全
        // if (m_Instance == nullptr)
        // {
        m_Instance = new ConnectDataBase();
        // }
    }
    return m_Instance;
}

ConnectDataBase::ConnectDataBase()
{
    // 首先尝试使用 ODBC 驱动（与用户偏好兼容），失败则回退到本地 SQLite 文件库
    if (QSqlDatabase::isDriverAvailable("QODBC"))
    {
        m_DataBase = QSqlDatabase::addDatabase("QODBC");
        m_DataBase.setHostName("localhost");
        m_DataBase.setDatabaseName("library");
        m_DataBase.setPort(3306);
        if (!m_DataBase.open())
        {
            qDebug() << "QODBC open failed:" << m_DataBase.lastError().text();
            // 清理无效连接，回退
            QSqlDatabase::removeDatabase(QSqlDatabase::defaultConnection);
            m_DataBase = QSqlDatabase();
        }
        else
        {
            qDebug() << "Connected via QODBC (DSN=library)";
            return;
        }
    }

    // 回退到 SQLite（单文件）以保证功能可用
    if (QSqlDatabase::isDriverAvailable("QSQLITE"))
    {
        m_DataBase = QSqlDatabase::addDatabase("QSQLITE");
        // 数据库文件位于可执行程序当前目录，文件名 library.db
        m_DataBase.setDatabaseName("library.db");
    }
    else
    {
        qDebug() << "QSQLITE driver is not available!";
    }
}

ConnectDataBase::~ConnectDataBase()
{
    if (m_DataBase.isOpen())
    {
        m_DataBase.close();
    }
    QSqlDatabase::removeDatabase(QSqlDatabase::defaultConnection); // 移除连接
}

bool ConnectDataBase::OpenDataBase()
{
    if (!m_DataBase.isValid())
    {
        qDebug() << "Invalid database connection!";
        return false;
    }

    if (!m_DataBase.open())
    {
        qDebug() << "Failed to open database:" << m_DataBase.lastError().text();
        return false;
    }

    return true;
}

// 其他方法实现...

bool ConnectDataBase::SelectResult(QSqlQuery *sqlquery, const QString &sql)
{
    if (!m_DataBase.isOpen())
    {
        qDebug() << "Database is not open!";
        return false;
    }

    if (!sqlquery->exec(sql))
    {
        qDebug() << "SQL execution failed:" << sqlquery->lastError().text();
        return false;
    }
    return true;
}

QString ConnectDataBase::InsertValue(const QString &sql, const int &num, QVector<QString> &values)
{
    QSqlQuery qsqlquery;
    // 将原来的 prepare/bind 改为直接拼接字符串，替换 SQL 中的第一个 n 个 '?'
    while (values.size())
    {
        QString execSql = sql;
        for (int i = 0; i < num; ++i)
        {
            if (values.empty())
                break;
            QString v = values.front();
            values.pop_front();
            // 简单转义单引号
            v.replace("'", "''");
            // 如果是数字且看起来像整数，则不加引号
            bool ok;
            v.toInt(&ok);
            QString rep = ok ? v : QString("'%1'").arg(v);
            int pos = execSql.indexOf('?');
            if (pos >= 0)
                execSql.replace(pos, 1, rep);
            else
                execSql += QString(" %1").arg(rep);
        }
        if (!qsqlquery.exec(execSql))
        {
            std::cout << qsqlquery.lastError().text().toStdString() << std::endl;
            return qsqlquery.lastError().text();
        }
    }
    return "Success";
}

QString ConnectDataBase::UpdateValue(QVector<QString> &sql)
{
    QSqlQuery qsqlquery;
    while (sql.size())
    {
        if (sql.front() == "")
        {
            sql.pop_front();
            continue;
        }
        try
        {
            if (!qsqlquery.exec(sql.front()))
                throw false;
        }
        catch (bool &)
        {
            std::cout << qsqlquery.lastError().text().toStdString() << std::endl;
            return qsqlquery.lastError().text();
        }
        sql.pop_front();
    }

    return "Success";
}

QString ConnectDataBase::DeletValue(const QString &sql)
{
    QSqlQuery qsqlquery;

    try
    {
        if (!qsqlquery.exec(sql))
            throw false;
    }
    catch (bool &)
    {
        std::cout << qsqlquery.lastError().text().toStdString() << std::endl;
        return qsqlquery.lastError().text();
    }

    return "Success";
}

int ConnectDataBase::CallPro(const QString &sql)
{
    QSqlQuery qsqlquery(sql);

    if (qsqlquery.exec())
    {
        qsqlquery.next();
        return qsqlquery.value(0).toString().toInt();
    }
    else
    {
        std::cout << qsqlquery.lastError().text().toStdString() << std::endl;
        return -1;
    }
}
