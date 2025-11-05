QT       += core gui sql serialport axcontainer network

greaterThan(QT_MAJOR_VERSION, 4): QT += widgets

CONFIG += c++11
QMAKE_CXXFLAGS += -execution-charset:utf-8
QMAKE_CXXFLAGS += -source-charset:utf-8
# The following define makes your compiler emit warnings if you use
# any Qt feature that has been marked deprecated (the exact warnings
# depend on your compiler). Please consult the documentation of the
# deprecated API in order to know how to port your code away from it.
DEFINES += QT_DEPRECATED_WARNINGS
TEMPLATE = app
# You can also make your code fail to compile if it uses deprecated APIs.
# In order to do so, uncomment the following line.
# You can also select to disable deprecated APIs only up to a certain version of Qt.
#DEFINES += QT_DISABLE_DEPRECATED_BEFORE=0x060000    # disables all the APIs deprecated before Qt 6.0.0

INCLUDEPATH += $$PWD/.
DEPENDPATH += $$PWD/.
INCLUDEPATH += $$PWD/include/halcon
INCLUDEPATH += $$PWD/include/halcon/halconcpp

INCLUDEPATH += $$PWD/include/IMV/
INCLUDEPATH += $$PWD/include/huaray/
#INCLUDEPATH += $$PWD/include/Hik/
#INCLUDEPATH += $$PWD/include/Hik/GenICam

# QXLSX_PARENTPATH=$$PWD/QXlsx/
# QXLSX_HEADERPATH=$$PWD/QXlsx/header/
# QXLSX_SOURCEPATH=$$PWD/QXlsx/source/

include($$PWD/QXlsx/QXlsx.pri)

LIBS += -L$$PWD/lib/huaray/ -lMVSDKmd
LIBS += -L$$PWD/lib/halcon/ -lhalconcpp
#LIBS += -L$$PWD/lib/hik/ -lMvCameraControl
#LIBS += -L$$PWD/lib/hik/ -lopencv_world3415

SOURCES += \
    #../../qtproject/GJ/voice_System/threadsingleton.cpp \
    CammerWidget.cpp \
    Halcon/LocationArithmetic.cpp \
    Halcon/QtHalconWin.cpp \
    #HikCamera/CameraBase.cpp \
    #HikCamera/CameraHik.cpp \
    QsLog/QsLog.cpp \
    QsLog/QsLogDest.cpp \
    QsLog/QsLogDestConsole.cpp \
    QsLog/QsLogDestFile.cpp \
    QsLog/QsLogDestFunctor.cpp \
    datamanager.cpp \
    dataqueuemanager.cpp \
    dataupload.cpp \
    dialog.cpp \
    #hik_controller.cpp \
    #hikcamerawidget.cpp \
    imagecodeprocessor.cpp \
    main.cpp \
    mainwindow.cpp \
    qHidDevice.cpp \
    querydialog.cpp \
    querywidget.cpp \
    widget.cpp

HEADERS += \
    ../../qtproject/GJ/voice_System/threadsingleton.h \
    CammerWidget.h \
    Halcon/LocationArithmetic.h \
    Halcon/QtHalconArithmetic.hpp \
    Halcon/QtHalconWin.h \
    HikCamera/CameraBase.h \
    HikCamera/CameraHik.h \
    QsLog/QsLog.h \
    QsLog/QsLogDest.h \
    QsLog/QsLogDestConsole.h \
    QsLog/QsLogDestFile.h \
    QsLog/QsLogDestFunctor.h \
    QsLog/QsLogDisableForThisFile.h \
    QsLog/QsLogLevel.h \
    datamanager.h \
    dataqueuemanager.h \
    dataupload.h \
    dialog.h \
    hik_controller.h \
    #hikcamerawidget.h \
    imagecodeprocessor.h \
    mainwindow.h \
    qHidDevice.h \
    querydialog.h \
    querywidget.h \
    serialport.h \
    widget.h

FORMS += \
    cammerwidget.ui \
    #hikcamerawidget.ui \
    mainwindow.ui \
    querydialog.ui \
    querywidget.ui \
    widget.ui

# Default rules for deployment.
qnx: target.path = /tmp/$${TARGET}/bin
else: unix:!android: target.path = /opt/$${TARGET}/bin
!isEmpty(target.path): INSTALLS += target

#DISTFILES += \
#    HikCamera/CameraHik.pri

#RESOURCES += \
#    resource.qrc


LIBS += -L$$PWD/lib/halcon/ -llibiomp5md
PRE_TARGETDEPS += $$PWD/lib/halcon/libiomp5md.lib
INCLUDEPATH += $$PWD/lib/halcon
DEPENDPATH += $$PWD/lib/halcon




INCLUDEPATH += $$PWD/depends
DEPENDPATH += $$PWD/depends



LIBS += -L$$PWD/lib/mvp/ -lBarcode64
LIBS += -L$$PWD/lib/mvp/ -lMvsFilters64
LIBS += -L$$PWD/lib/mvp/ -lMvsSupport64

INCLUDEPATH += $$PWD/include/MvpInclude

INCLUDEPATH += $$PWD/include/MvpInclude/Algorithms

INCLUDEPATH += $$PWD/include/MvpInclude/Algorithms/MvpFilters
