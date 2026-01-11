#include "readermanagerwidget.h"
#include "ui_ReaderManagerWidget.h"
#include "connectdatabase.h"

#include <QMessageBox>
#include <QFormLayout>
#include <QDialogButtonBox>
#include <QLineEdit>
#include <QComboBox>
#include <QSqlTableModel>
#include <QAbstractItemView>
#include <QPushButton>
#include <QSettings>
#include <QCryptographicHash>
#include <QSqlQuery>
#include <QSqlError>
#include <QDebug>
#include <QTimer>
ReaderManagerWidget::ReaderManagerWidget(QWidget *parent)
    : QWidget{parent}, ui(new Ui::ReaderManagerWidget)
{
    ui->setupUi(this);

    // 确保数据库已打开
    ConnectDataBase *db = ConnectDataBase::GetInstance();
    if (!db || !db->OpenDataBase())
    {
        qWarning() << "ReaderManagerWidget: 数据库未打开";
    }

    // 模型初始化
    m_model = new QSqlTableModel(this);
    m_model->setTable("reader");
    m_model->setEditStrategy(QSqlTableModel::OnManualSubmit);

    ui->tableView_readers->setModel(m_model);
    ui->tableView_readers->setSelectionBehavior(QAbstractItemView::SelectRows);
    ui->tableView_readers->setSelectionMode(QAbstractItemView::SingleSelection);
    ui->tableView_readers->setEditTriggers(QAbstractItemView::NoEditTriggers);

    // 信号由 uic 的 connectSlotsByName 自动连接，避免重复连接导致回调被调用多次

    loadReaderTypes();
    loadReaders();
}

ReaderManagerWidget::~ReaderManagerWidget()
{
    delete ui;
}

void ReaderManagerWidget::loadReaderTypes()
{
    ui->comboBox_readerType->clear();
    ui->comboBox_readerType->addItem("全部", QVariant());

    QSqlQuery q;
    if (!q.exec("SELECT type_id, type_name FROM reader_type ORDER BY type_id"))
    {
        qWarning() << "加载读者类别失败:" << q.lastError().text();
        return;
    }
    while (q.next())
    {
        int id = q.value(0).toInt();
        QString name = q.value(1).toString();
        ui->comboBox_readerType->addItem(name, id);
    }
}

void ReaderManagerWidget::loadReaders()
{
    QString filter;

    // 根据类别过滤
    QVariant typeData = ui->comboBox_readerType->currentData();
    if (typeData.isValid())
    {
        filter += QString("type_id=%1").arg(typeData.toInt());
    }

    // 根据搜索框过滤（按 id 或 名称）
    QString key = ui->le_searchReader->text().trimmed();
    if (!key.isEmpty())
    {
        QString kf = QString("(reader_id LIKE '%1%' OR reader_name LIKE '%1%')").arg(key);
        if (!filter.isEmpty())
            filter += " AND ";
        filter += kf;
    }

    m_model->setFilter(filter);
    m_model->select();

    // 设置部分列标题友好显示
    m_model->setHeaderData(0, Qt::Horizontal, QObject::tr("读者证号"));
    m_model->setHeaderData(1, Qt::Horizontal, QObject::tr("姓名"));
    m_model->setHeaderData(2, Qt::Horizontal, QObject::tr("类别ID"));
    m_model->setHeaderData(3, Qt::Horizontal, QObject::tr("性别"));
    m_model->setHeaderData(4, Qt::Horizontal, QObject::tr("电话"));
    m_model->setHeaderData(5, Qt::Horizontal, QObject::tr("邮箱"));
}

void ReaderManagerWidget::on_btn_refreshReader_clicked()
{
    loadReaderTypes();
    loadReaders();
}

void ReaderManagerWidget::on_le_searchReader_returnPressed()
{
    loadReaders();
}

void ReaderManagerWidget::on_comboBox_readerType_currentIndexChanged(int)
{
    loadReaders();
}

static QDialog *createReaderDialog(QWidget *parent, const QString &id = QString(), const QString &name = QString(), int typeId = -1, const QString &gender = QString(), const QString &phone = QString(), const QString &email = QString())
{
    QDialog *dlg = new QDialog(parent);
    dlg->setWindowTitle(id.isEmpty() ? QObject::tr("添加读者") : QObject::tr("修改读者"));

    QFormLayout *form = new QFormLayout(dlg);
    QLineEdit *le_id = new QLineEdit(id, dlg);
    QLineEdit *le_name = new QLineEdit(name, dlg);
    QComboBox *cb_type = new QComboBox(dlg);
    cb_type->setObjectName("cb_type");
    // 填充类别来自数据库
    QSqlQuery q;
    q.exec("SELECT type_id, type_name FROM reader_type ORDER BY type_id");
    while (q.next())
        cb_type->addItem(q.value(1).toString(), q.value(0));
    if (typeId != -1)
    {
        int idx = cb_type->findData(typeId);
        if (idx >= 0)
            cb_type->setCurrentIndex(idx);
    }
    QComboBox *cb_gender = new QComboBox(dlg);
    cb_gender->setObjectName("cb_gender");
    cb_gender->addItems({"", "M", "F"});
    if (!gender.isEmpty())
    {
        int gi = cb_gender->findText(gender);
        if (gi >= 0)
            cb_gender->setCurrentIndex(gi);
    }
    QLineEdit *le_phone = new QLineEdit(phone, dlg);
    QLineEdit *le_email = new QLineEdit(email, dlg);

    form->addRow(QObject::tr("证号"), le_id);
    form->addRow(QObject::tr("姓名"), le_name);
    form->addRow(QObject::tr("类别"), cb_type);
    form->addRow(QObject::tr("性别"), cb_gender);
    form->addRow(QObject::tr("电话"), le_phone);
    form->addRow(QObject::tr("邮箱"), le_email);

    QDialogButtonBox *bb = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, dlg);
    form->addWidget(bb);
    QObject::connect(bb, &QDialogButtonBox::accepted, dlg, &QDialog::accept);
    QObject::connect(bb, &QDialogButtonBox::rejected, dlg, &QDialog::reject);

    return dlg;
}

void ReaderManagerWidget::on_btn_addReader_clicked()
{
    QDialog *dlg = createReaderDialog(this);
    if (dlg->exec() != QDialog::Accepted)
    {
        delete dlg;
        return;
    }

    // 获取字段
    QLineEdit *le_id = dlg->findChild<QLineEdit *>();
    QList<QLineEdit *> edits = dlg->findChildren<QLineEdit *>();
    if (edits.isEmpty())
    {
        delete dlg;
        return;
    }
    QString id = edits.at(0)->text().trimmed();
    QString name = edits.at(1)->text().trimmed();
    QComboBox *cb_type = dlg->findChild<QComboBox *>("cb_type");
    int typeId = cb_type ? cb_type->currentData().toInt() : -1;
    QComboBox *cb_gender = dlg->findChild<QComboBox *>("cb_gender");
    QString gender = cb_gender ? cb_gender->currentText() : QString();
    QString phone = edits.at(2)->text().trimmed();
    QString email = edits.at(3)->text().trimmed();

    if (id.isEmpty() || name.isEmpty())
    {
        QMessageBox::warning(this, tr("提示"), tr("证号和姓名不能为空"));
        delete dlg;
        return;
    }

    QSqlQuery q;
    QString sid = id;
    sid.replace("'", "''");
    QString sname = name;
    sname.replace("'", "''");
    QString sgender = gender;
    sgender.replace("'", "''");
    QString sphone = phone;
    sphone.replace("'", "''");
    QString semail = email;
    semail.replace("'", "''");
    QString sql = QString("INSERT INTO reader (reader_id, reader_name, type_id, gender, phone, email) VALUES ('%1', '%2', %3, '%4', '%5', '%6')")
                      .arg(sid, sname, QString::number(typeId), sgender, sphone, semail);
    if (!q.exec(sql))
    {
        QMessageBox::critical(this, tr("错误"), q.lastError().text());
    }
    else
    {
        QTimer::singleShot(150, this, [this]()
                           {
            loadReaders();
            if (m_model) m_model->select();
            ui->tableView_readers->viewport()->update(); });
    }
    delete dlg;
}

void ReaderManagerWidget::on_btn_modifyReader_clicked()
{
    QModelIndex idx = ui->tableView_readers->currentIndex();
    if (!idx.isValid())
    {
        QMessageBox::information(this, tr("提示"), tr("请先选择一行记录"));
        return;
    }
    int row = idx.row();
    QString id = m_model->data(m_model->index(row, 0)).toString();
    QString name = m_model->data(m_model->index(row, 1)).toString();
    int typeId = m_model->data(m_model->index(row, 2)).toInt();
    QString gender = m_model->data(m_model->index(row, 3)).toString();
    QString phone = m_model->data(m_model->index(row, 4)).toString();
    QString email = m_model->data(m_model->index(row, 5)).toString();

    QDialog *dlg = createReaderDialog(this, id, name, typeId, gender, phone, email);
    // 禁止更改 ID
    QLineEdit *le_id = dlg->findChild<QLineEdit *>();
    if (le_id)
        le_id->setReadOnly(true);

    if (dlg->exec() != QDialog::Accepted)
    {
        delete dlg;
        return;
    }

    QList<QLineEdit *> edits = dlg->findChildren<QLineEdit *>();
    QString newName = edits.at(1)->text().trimmed();
    QComboBox *cb_type = dlg->findChild<QComboBox *>("cb_type");
    int newTypeId = cb_type ? cb_type->currentData().toInt() : -1;
    QComboBox *cb_gender = dlg->findChild<QComboBox *>("cb_gender");
    QString newGender = cb_gender ? cb_gender->currentText() : QString();
    QString newPhone = edits.at(2)->text().trimmed();
    QString newEmail = edits.at(3)->text().trimmed();

    QSqlQuery q;
    QString snewName = newName;
    snewName.replace("'", "''");
    QString snewGender = newGender;
    snewGender.replace("'", "''");
    QString snewPhone = newPhone;
    snewPhone.replace("'", "''");
    QString snewEmail = newEmail;
    snewEmail.replace("'", "''");
    QString sidEsc = id;
    sidEsc.replace("'", "''");
    QString sql = QString("UPDATE reader SET reader_name = '%1', type_id = %2, gender = '%3', phone = '%4', email = '%5', update_time = NOW() WHERE reader_id = '%6'")
                      .arg(snewName, QString::number(newTypeId), snewGender, snewPhone, snewEmail, sidEsc);
    if (!q.exec(sql))
    {
        QMessageBox::critical(this, tr("错误"), q.lastError().text());
    }
    else
    {
        QTimer::singleShot(150, this, [this]()
                           {
            loadReaders();
            if (m_model) m_model->select();
            ui->tableView_readers->viewport()->update(); });
    }
    delete dlg;
}

void ReaderManagerWidget::on_btn_deleteReader_clicked()
{
    QModelIndex idx = ui->tableView_readers->currentIndex();
    if (!idx.isValid())
    {
        QMessageBox::information(this, tr("提示"), tr("请先选择一行记录"));
        return;
    }
    int row = idx.row();
    QString id = m_model->data(m_model->index(row, 0)).toString();

    if (QMessageBox::question(this, tr("确认删除"), tr("确定删除读者 %1 ?").arg(id)) != QMessageBox::Yes)
        return;

    QSqlQuery q;
    QString sidEsc = id;
    sidEsc.replace("'", "''");
    QString sql = QString("DELETE FROM reader WHERE reader_id = '%1'").arg(sidEsc);
    if (!q.exec(sql))
    {
        QMessageBox::critical(this, tr("错误"), q.lastError().text());
    }
    else
    {
        QTimer::singleShot(150, this, [this]()
                           {
            loadReaders();
            if (m_model) m_model->select();
            ui->tableView_readers->viewport()->update(); });
    }
}
