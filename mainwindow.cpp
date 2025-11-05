#include "mainwindow.h"
#include "ui_mainwindow.h"
#include <QIcon>
#include "datamanager.h"
#include "QsLog/QsLog.h"
#include <QTimer>
#include "querywidget.h"
#include "querydialog.h"
MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
    , dialog(new Dialog(this))
{

    ui->setupUi(this);
    setWindowTitle("电能表分选软件");
    initUiLogger(this);
    //ui->pushButton_add_ex1->setVisible(false);
    //ui->pushButton_add_ex2->setVisible(false);
    //ui->pushButton_add_in1->setVisible(false);
    //ui->pushButton_add_in2->setVisible(false);
    ui->pushButton_add_in2->setEnabled(false);
    ui->pushButton_history_listAll->setVisible(false);
    ui->pushButton_current_listAll->setVisible(false);
    DataManager::instance()->creatTable();
    DataManager::instance()->creatBoxInfoTable();
    //connect(hidDevice,&QHIDdecice::externalCode,this,&MainWindow::onCodeDetected);
    //connect(portDevice,&SerialPortModule::codeDatadetect,this,&MainWindow::onCodeDetected);
    //connect(ui->widget_2,&CammerWidget::HalconCodeDetected  ,this,&MainWindow::onHalconDetected);
    connect(ui->widget_2,&CammerWidget::HalconDetected,this,&MainWindow::onHalconListDetected);
    connect(ui->widget_2,&CammerWidget::CameraImage,this,&MainWindow::on_get_CameraImage);
    //connect(this,&MainWindow::fakeCode,portDevice,&SerialPortModule::onFakeCode);
    //一整箱电表 图片 条码就绪
    qRegisterMetaType<QList<DevInfo>>("QList<DevInfo>");
    connect(ui->widget_2,SIGNAL(HalconDetecTotal(QList<DevInfo>&)),this,SLOT(onHalconTotalDetected(QList<DevInfo>&)));
    //启动队列管理线程
    queueManager = new DataQueueManager(boxDevQueue,queueMutex,queueCondition,this);
    queueManager->start();
    QTimer::singleShot(500,this,&MainWindow::newHidDevice);

    connect(&imageprocess,&ImageCodeProcessor::addBoxInfo,DataManager::instance(),&DataManager::onBoxDataInsert);
    connect(queueManager,&DataQueueManager::saveDevList,DataManager::instance(),&DataManager::onDevListInsert);
    connect(this,&MainWindow::uploadUIState,DataManager::instance(),&DataManager::onUIstateChanged);
    connect(&imageprocess,&ImageCodeProcessor::halcondetect,ui->widget_2,&CammerWidget::onHalconDetectNow);
}

MainWindow::~MainWindow()
{
    if(queueManager != nullptr){
        queueManager->stop();
        queueManager->quit();
    }



    delete ui;
}

void MainWindow::initUiLogger(MainWindow *window)
{
    //init ui logger
    QsLogging::Logger& logger =  QsLogging::Logger::instance();
    logger.setLoggingLevel(QsLogging::DebugLevel);
    QsLogging::DestinationPtr objectDestination(QsLogging::DestinationFactory::MakeFunctorDestination(window,SLOT(logforUI(QString))));
    logger.addDestination(objectDestination);
}

void MainWindow::newHidDevice()
{
    connect(&hidWidget,&Widget::externalCode,this,&MainWindow::onCodeDetected);
    hidWidget.setFixedSize(10,10);
    hidWidget.show();
    hidWidget.raise();
    

}

void MainWindow::externalCodeProcessed(const QString &external)
{
   //外箱条码更新到UI
    ui->label_currentExternal->setText(external);
    queueMutex.lock();
    bool found = false;//查找
    for(auto& data: boxDevQueue){
        if(!data->externalReady){
            //缺少外箱条码的数据
            data->BoxCode = external;
            data->externalReady = true;
            found = true;
            break;
        }
    }
    if(!found){
        //没找到说明外箱条码先就绪
        //DataUnitPtr newData = QSharedPointer<DataUnit>::create();
        boxDevPtr newData = QSharedPointer<BoxInfo>::create();
        newData->BoxCode = external;
        newData->externalReady = true;

        //入队列
        boxDevQueue.clear();
        boxDevQueue.enqueue(newData);
    }
    queueMutex.unlock();
    queueCondition.wakeAll();
}

void MainWindow::internalCodeProcessed(const QStringList &internal)
{
//    //条码个数发送给主窗口
//    ui->label_currentProductCnt->setText(QString::number(internal.size()));
//    //数据发送给dialog窗口缓存
//    dialog->setData(internal);

//    queueMutex.lock();

//    bool found = false;

//    for(auto& data:dataQueue){
//        if(!data->internalReady){
//            //缺少内部条码的数据
//            data->productCode = internal;
//            data->internalReady = true;
//            found = true;
//            break;
//        }
//    }

//    if(!found){
//        //没找到说明箱内条码先就绪
//        DataUnitPtr newData = QSharedPointer<DataUnit>::create();
//        newData->productCode = internal;
//        newData->internalReady = true;

//        //入队列
//        dataQueue.clear();
//        dataQueue.enqueue(newData);
//    }

//    queueMutex.unlock();
//    queueCondition.wakeAll();
}

void MainWindow::internalDevProcessed(const QList<DevInfo> &devList)
{
    //条码个数发送给主窗口
    qDebug()<<"internalDevProcessed dev list size :"<<devList.size();
    ui->label_currentProductCnt->setText(QString::number(devList.size()));
    //数据发送给dialog窗口缓存
    //dialog->setData(internal);

    queueMutex.lock();

    bool found = false;

    for(auto& data:boxDevQueue){
        if(!data->internalReady){
            //外箱码就绪 缺少内部条码的数据
            data->packages = devList;
            data->internalReady = true;
            found = true;
            break;
        }
    }

    if(!found){
        //没找到说明箱内条码先就绪
        boxDevPtr newData = QSharedPointer<BoxInfo>::create();
        newData->packages = devList;
        newData->internalReady = true;

        //入队列
        boxDevQueue.clear();
        boxDevQueue.enqueue(newData);
    }

    queueMutex.unlock();
    queueCondition.wakeAll();
}

void MainWindow::on_pushButton_current_listAll_clicked()
{
    //显示条码对话框
    dialog->exec();
}

void MainWindow::on_pushButton_add_ex1_clicked()
{
////    //模拟外箱条码
//    QString str = QString("CADD22");
//    //emit fakeCode(str);
//    externalCodeProcessed(str);
//    imageprocess.setBarCode(str);

    //QLOG_DEBUG()<<QStringLiteral("上传成功,外箱编号:");
    DataManager::instance()->processUpload();
    //DataManager::instance()->imageUpload();
}
void MainWindow::logforUI(const QString &message)
{
    ui->textEdit->append(message);
}

void MainWindow::onCodeDetected(const QString &code)
{
    qDebug()<<"on HID device Detected:"<<code;
    imageprocess.setBarCode(code);
    externalCodeProcessed(code);
}

void MainWindow::onHalconDetected(const QString &code)
{
    QLOG_DEBUG()<<"onHalconDetected:"<<code;
//    QStringList list;
//    list.clear();
//    list<<code;
    //    internalCodeProcessed(list);
}

void MainWindow::onHalconListDetected(QList<QString> codeList)
{
    QStringList list;
    list.clear();
    for(auto code : codeList){
        list<<code;
    }
    QLOG_DEBUG()<<"onHalconListDetected size:"<<list.size();
    internalCodeProcessed(list);
}

void MainWindow::onHalconTotalDetected(QList<DevInfo> &devlist)
{
    //qDebug()<<"onHalconTotalDetected devlist size:"<<devlist.size();
    //一整筐的电表码
    internalDevProcessed(devlist);
}

void MainWindow::on_pushButton_add_in1_clicked()
{
    //模拟箱内条码
//    QStringList list;
//    list.clear();
//    QString str1 = QString("OPO312");
//    QString str2 = QString("OPC442");
//    QLOG_DEBUG()<<"STR1:"<<str1;
//    QLOG_DEBUG()<<"STR2:"<<str2;
//    list<<str1<<str2;
//    internalCodeProcessed(list);

    DataManager::instance()->imageUpload();
}

void MainWindow::on_pushButton_add_ex2_clicked()
{
    //模拟外箱条码
//    QString str = QString("FFAY55");
//    QLOG_DEBUG()<<"str:"<<str;

//    externalCodeProcessed(str);
    DataManager::instance()->startUpload();
    ui->pushButton_add_ex2->setEnabled(false);
    ui->pushButton_add_in2->setEnabled(true);
}

void MainWindow::on_pushButton_add_in2_clicked()
{
    //模拟箱内条码
//    QStringList list;
//    list.clear();
//    QString str1 = QString("QRQ475");
//    QString str2 = QString("KMN875");
//    QLOG_DEBUG()<<"STR1:"<<str1;
//    QLOG_DEBUG()<<"STR2:"<<str2;
//    list<<str1<<str2;
//    internalCodeProcessed(list);

    DataManager::instance()->stopUpload();
    ui->pushButton_add_ex2->setEnabled(true);
    ui->pushButton_add_in2->setEnabled(false);
}



void MainWindow::onTimerOut()
{
    QLOG_DEBUG()<<"on timer out send data.";
    QStringList list;
    list.clear();
    QString str1 = QString("OPO3988");
    QString str2 = QString("OPC4420");
    QLOG_DEBUG()<<"STR1:"<<str1;
    QLOG_DEBUG()<<"STR2:"<<str2;
    list<<str1<<str2;
    dialog->setData(list);
    dialog->showData();
}


void MainWindow::on_pushButton_sql_clicked()
{
    QueryDialog* dialog = new QueryDialog(this);
    dialog->exec();// 以模态方式显不对话框，
    delete dialog;
}

void MainWindow::on_get_CameraImage(const QImage &image)
{
    qDebug()<<"MainWindow::on_get_CameraImage";
    if(image.isNull())
        qDebug()<<"invalid img";
    imageprocess.setImage(image);
}

void MainWindow::on_checkBox_stateChanged(int arg1)
{
    qDebug()<<"on upload data checked:"<<arg1;
    emit uploadUIState(arg1);
}
