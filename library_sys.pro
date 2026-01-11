QT       += core gui

greaterThan(QT_MAJOR_VERSION, 4): QT += widgets sql

CONFIG += c++17

# You can make your code fail to compile if it uses deprecated APIs.
# In order to do so, uncomment the following line.
#DEFINES += QT_DISABLE_DEPRECATED_BEFORE=0x060000    # disables all the APIs deprecated before Qt 6.0.0

SOURCES += \
    LoginDialog.cpp \
    bookinfomanagerwidget.cpp \
    bookitemmanagerwidget.cpp \
    borrowwidget.cpp \
    connectdatabase.cpp \
    ReaderTypeManagerWidget.cpp \
    UserManageWidget.cpp \
    finedetaildialog.cpp \
    finemanagewidget.cpp \
    main.cpp \
    mainwindow.cpp \
    publishermanagerwidget.cpp \
    readermanagerwidget.cpp \
    returnwidget.cpp

HEADERS += \
    LoginDialog.h \
    bookinfomanagerwidget.h \
    bookitemmanagerwidget.h \
    borrowwidget.h \
    connectdatabase.h \
    ReaderTypeManagerWidget.h \
    UserManageWidget.h \
    finedetaildialog.h \
    finemanagewidget.h \
    mainwindow.h \
    publishermanagerwidget.h \
    readermanagerwidget.h \
    returnwidget.h

FORMS += \
    BookInfoManagerWidget.ui \
    BookItemManagerWidget.ui \
    BorrowWidget.ui \
    ReaderTypeManagerWidget.ui \
    UserManageWidget.ui \
    FineDetailDialog.ui \
    FineManageWidget.ui \
    LoginDialog.ui \
    PublisherManagerWidget.ui \
    ReaderManagerWidget.ui \
    ReturnWidget.ui \
    mainwindow.ui

TRANSLATIONS += \
    library_sys_zh_CN.ts
CONFIG += lrelease
CONFIG += embed_translations

# Default rules for deployment.
qnx: target.path = /tmp/$${TARGET}/bin
else: unix:!android: target.path = /opt/$${TARGET}/bin
!isEmpty(target.path): INSTALLS += target
msvc {

    QMAKE_CFLAGS += /utf-8
    QMAKE_CXXFLAGS += /utf-8
}

DISTFILES += \
    library_sys.pro.user
