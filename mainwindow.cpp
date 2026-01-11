#include "mainwindow.h"
#include "ui_mainwindow.h"

#include <QMessageBox>
#include <QSqlDatabase>
#include <QSqlError>
#include <QDebug>

#include "connectdatabase.h"
#include <QTimer>
#include "readermanagerwidget.h"
#include "bookinfomanagerwidget.h"
#include "bookitemmanagerwidget.h"
#include "publishermanagerwidget.h"
#include "borrowwidget.h"
#include "returnwidget.h"
#include "finemanagewidget.h"
#include "finedetaildialog.h"
#include "ReaderTypeManagerWidget.h"

// 建议以后把数据库连接抽取到单独类，这里先简单演示
bool connectDatabase()
{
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
    qDebug() << "数据库连接成功（通过 ConnectDataBase）";
    return true;
}

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent), ui(new Ui::MainWindow)
{
    ui->setupUi(this);

    // 窗口标题
    setWindowTitle("图书馆管理系统");

    // 尝试连接数据库（建议移到单独的初始化函数或单例类）
    if (!connectDatabase())
    {
        QMessageBox::critical(this, "错误", "无法连接到数据库，程序部分功能将不可用！");
    }

    // 示例：设置状态栏初始信息
    ui->statusbar->showMessage("欢迎使用图书馆管理系统", 5000);

    // 最大化窗口（可选，根据需要）
    // showMaximized();

    // 由于 UI 中 action 对象名使用中文，自动连接可能无法工作，手动查找并连接（在 this 上查找）
    QAction *a_reader = this->findChild<QAction *>(QString::fromUtf8("action读者信息管理"));
    if (a_reader)
        connect(a_reader, &QAction::triggered, this, &MainWindow::on_actionReaderManager_triggered);

    QAction *a_reader_type = this->findChild<QAction *>(QString::fromUtf8("action读者类别管理"));
    if (a_reader_type)
        connect(a_reader_type, &QAction::triggered, this, &MainWindow::on_actionReaderType_triggered);

    QAction *a_book = this->findChild<QAction *>(QString::fromUtf8("action图书基本信息"));
    if (a_book)
        connect(a_book, &QAction::triggered, this, &MainWindow::on_actionBookManager_triggered);

    QAction *a_book_item = this->findChild<QAction *>(QString::fromUtf8("action馆藏信息"));
    if (a_book_item)
        connect(a_book_item, &QAction::triggered, this, &MainWindow::on_actionBookItem_triggered);

    QAction *a_publisher = this->findChild<QAction *>(QString::fromUtf8("action出版社信息"));
    if (a_publisher)
        connect(a_publisher, &QAction::triggered, this, &MainWindow::on_actionPublisher_triggered);

    QAction *a_borrow = this->findChild<QAction *>(QString::fromUtf8("action图书借阅"));
    if (a_borrow)
        connect(a_borrow, &QAction::triggered, this, &MainWindow::on_actionBorrow_triggered);

    QAction *a_return = this->findChild<QAction *>(QString::fromUtf8("action图书归还"));
    if (a_return)
        connect(a_return, &QAction::triggered, this, &MainWindow::on_actionReturn_triggered);

    QAction *a_fine_pay = this->findChild<QAction *>(QString::fromUtf8("action罚款缴费"));
    if (a_fine_pay)
        connect(a_fine_pay, &QAction::triggered, this, &MainWindow::on_actionFinePay_triggered);

    QAction *a_fine_query = this->findChild<QAction *>(QString::fromUtf8("action罚款查询"));
    if (a_fine_query)
        connect(a_fine_query, &QAction::triggered, this, &MainWindow::on_actionFineQuery_triggered);

    QAction *a_exit = this->findChild<QAction *>(QString::fromUtf8("action退出"));
    if (a_exit)
        connect(a_exit, &QAction::triggered, this, &MainWindow::on_actionExit_triggered);
}

MainWindow::~MainWindow()
{
    delete ui;
}

// 示例槽函数 - 读者管理
void MainWindow::on_actionReaderManager_triggered()
{
    if (!m_readerWidget)
    {
        m_readerWidget = new ReaderManagerWidget(this);
        ui->stackedWidget->addWidget(m_readerWidget);
    }
    ui->stackedWidget->setCurrentWidget(m_readerWidget);
    // 切换到读者管理时主动刷新数据
    QTimer::singleShot(50, this, [this]()
                       {
        if (m_readerWidget)
        {
            // 使用公开的刷新槽（按钮槽为 public slots）
            m_readerWidget->on_btn_refreshReader_clicked();
        } });
}

// 其他菜单/按钮的实现类似...
void MainWindow::on_actionBookManager_triggered()
{
    if (!m_bookInfoWidget)
    {
        m_bookInfoWidget = new BookInfoManagerWidget(this);
        ui->stackedWidget->addWidget(m_bookInfoWidget);
    }
    ui->stackedWidget->setCurrentWidget(m_bookInfoWidget);
    QTimer::singleShot(50, this, [this]()
                       {
        if (m_bookInfoWidget)
        {
            m_bookInfoWidget->on_btn_refreshBooks_clicked();
        } });
}

void MainWindow::on_actionBookItem_triggered()
{
    if (!m_bookItemWidget)
    {
        m_bookItemWidget = new BookItemManagerWidget(this);
        ui->stackedWidget->addWidget(m_bookItemWidget);
    }
    ui->stackedWidget->setCurrentWidget(m_bookItemWidget);
    QTimer::singleShot(50, this, [this]()
                       {
        if (m_bookItemWidget)
        {
            m_bookItemWidget->refreshItems();
        } });
}

void MainWindow::on_actionPublisher_triggered()
{
    if (!m_publisherWidget)
    {
        m_publisherWidget = new PublisherManagerWidget(this);
        ui->stackedWidget->addWidget(m_publisherWidget);
    }
    ui->stackedWidget->setCurrentWidget(m_publisherWidget);
}

void MainWindow::on_actionReaderType_triggered()
{
    if (!m_readerTypeWidget)
    {
        m_readerTypeWidget = new ReaderTypeManagerWidget(this);
        ui->stackedWidget->addWidget(m_readerTypeWidget);
    }
    ui->stackedWidget->setCurrentWidget(m_readerTypeWidget);
}

void MainWindow::on_actionBorrow_triggered()
{
    if (!m_borrowWidget)
    {
        m_borrowWidget = new BorrowWidget(this);
        ui->stackedWidget->addWidget(m_borrowWidget);
    }
    ui->stackedWidget->setCurrentWidget(m_borrowWidget);
}

void MainWindow::on_actionReturn_triggered()
{
    if (!m_returnWidget)
    {
        m_returnWidget = new ReturnWidget(this);
        ui->stackedWidget->addWidget(m_returnWidget);
    }
    ui->stackedWidget->setCurrentWidget(m_returnWidget);
}

void MainWindow::on_actionFinePay_triggered()
{
    if (!m_fineWidget)
    {
        m_fineWidget = new FineManageWidget(this);
        ui->stackedWidget->addWidget(m_fineWidget);
    }
    ui->stackedWidget->setCurrentWidget(m_fineWidget);
}

void MainWindow::on_actionFineQuery_triggered()
{
    if (!m_fineDetailDialog)
    {
        m_fineDetailDialog = new FineDetailDialog(this);
    }
    m_fineDetailDialog->show();
    m_fineDetailDialog->raise();
    m_fineDetailDialog->activateWindow();
}

void MainWindow::on_actionExit_triggered()
{
    close();
}
