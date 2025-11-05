//#include "hikcamerawidget.h"
//#include "ui_hikcamerawidget.h"

//HikCameraWidget::HikCameraWidget(QWidget *parent) :
//    QWidget(parent),
//    ui(new Ui::HikCameraWidget)
//{
//    ui->setupUi(this);

//}

//HikCameraWidget::~HikCameraWidget()
//{
//    delete ui;
//}

//void HikCameraWidget::hikImageResult(Mat)
//{

//}

//void HikCameraWidget::slotReceiveQImage(QImage &image)
//{
//    qDebug()<<"receive 1 image";
//    void signMainImage(QImage& image);
//}

//void HikCameraWidget::on_pushButton_getCamList_clicked()
//{
//    //初始化
//    CameraHik tmpCam;
//    QStringList list = tmpCam.GetCameraList();
//    qDebug()<<"camera list:" << list.size();

//    for(int i=0;i<list.size();++i){
//        QStringList tmpInfo = list[i].split("&");
//        QString cameraInfo = list[i];
//        cam = new CameraHik;
//        cam->setCallBack(this);
//        cam->initTriggerSource();
//        cam->Init();
//        cam->OpenDevice();
//        qRegisterMetaType<uint64_t>("uint64_t");
//        connect(cam, SIGNAL(callbackshowImage(unsigned char*, int, int, uint64_t)), this, SLOT(showImage(unsigned char*, int, int, uint64_t)));
//        break;
//    }
//}

//void HikCameraWidget::on_pushButton_startGrab_clicked()
//{
//    if(cam)
//        cam->StartGenImg();
//}

//void HikCameraWidget::on_pushButton_stopGrab_clicked()
//{
//    if(cam){
//        cam->stopGenImg();
//    }
//}

//void HikCameraWidget::showImage(unsigned char *pRgbFrameBuf, int nWidth, int nHeigth, uint64_t MvGvspPixelType)
//{
//    QImage image;
//    qDebug()<<"HikCameraWidget showImage";
//    if (NULL == pRgbFrameBuf ||nWidth == 0 || nHeigth == 0)
//    {
//            qDebug()<<"image is invalid";
//            //printf("%s image is invalid.\n", __FUNCTION__);
//            return;
//    }
//    //黑白
//    if (PixelType_Gvsp_Mono8 == MvGvspPixelType || PixelType_Gvsp_Mono10 == MvGvspPixelType || PixelType_Gvsp_Mono12 == MvGvspPixelType){
//        image = QImage(pRgbFrameBuf, nWidth, nHeigth, QImage::Format_Grayscale8);
//        qDebug()<<"grayscale showImage";
//    }else{
//        image = QImage(pRgbFrameBuf,nWidth, nHeigth, QImage::Format_RGB888);
//    }

//    QImage imageScale = image.scaled(QSize(ui->label_Pixmap->width(), ui->label_Pixmap->height()));
//    QPixmap pixmap = QPixmap::fromImage(imageScale);
//    ui->label_Pixmap->setPixmap(pixmap);
//    //free(pRgbFrameBuf);
//}

//void HikCameraWidget::on_pushButton_openCamera_clicked()
//{
//    if(cam){
//        QString str="software";
//        cam->SetTriggerMode(str);
//    }

//}

//void HikCameraWidget::on_pushButton_openCamera_2_clicked()
//{
//    if(cam){
//        cam->TriggerSoftwareExecute();
//    }
//}
