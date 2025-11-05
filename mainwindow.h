#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include "serialport.h"
#include "dataqueuemanager.h"
#include "dialog.h"
#include "qHidDevice.h"
#include "widget.h"
#include <QSqlQueryModel>
#include "imagecodeprocessor.h"
#include "querydialog.h"
QT_BEGIN_NAMESPACE
namespace Ui { class MainWindow; }
QT_END_NAMESPACE

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();
    void initUiLogger(MainWindow* window);

public slots:

    void newHidDevice();
    void externalCodeProcessed(const QString& external);
    void internalCodeProcessed(const QStringList& internal);
    void internalDevProcessed(const QList<DevInfo>&  devList);
    void on_pushButton_current_listAll_clicked();

    void on_pushButton_add_ex1_clicked();

    void on_pushButton_add_in1_clicked();

    void on_pushButton_add_ex2_clicked();

    void on_pushButton_add_in2_clicked();

    void onTimerOut();
    void logforUI(const QString& message);
    void onCodeDetected(const QString& code);
    void onHalconDetected(const QString& code);
    void onHalconListDetected(QList<QString> codeList);
    void onHalconTotalDetected(QList<DevInfo>& devlist);
    void on_pushButton_sql_clicked();

    void on_get_CameraImage(const QImage& image);

signals:
    void updateDialog(const QStringList& datalist);
    void fakeCode(const QString& code);
    //void fakeInterCode(const QString& code);
    void uploadUIState(int state);
private slots:
    void on_checkBox_stateChanged(int arg1);

private:

    Ui::MainWindow *ui;
    Dialog* dialog;
    SerialPortModule* portDevice;
    QHIDdecice* hidDevice;
    QTimer* timer;
    //数据队列
    //QQueue<DataUnitPtr> dataQueue;
    QQueue<boxDevPtr> boxDevQueue;
    QMutex queueMutex;
    QWaitCondition queueCondition;
    DataQueueManager* queueManager;//队列管理对象
    Widget hidWidget;
    ImageCodeProcessor imageprocess;

};
#endif // MAINWINDOW_H
