//#ifndef HIKCAMERAWIDGET_H
//#define HIKCAMERAWIDGET_H

//#include <QWidget>
//#include "HikCamera/CameraHik.h"
//namespace Ui {
//class HikCameraWidget;
//}

//class HikCameraWidget : public QWidget ,public HikImageCallBack
//{
//    Q_OBJECT

//public:
//    explicit HikCameraWidget(QWidget *parent = nullptr);
//    ~HikCameraWidget();
//    virtual void hikImageResult(cv::Mat);

//private slots:
//    void slotReceiveQImage(QImage& image);
//    void on_pushButton_getCamList_clicked();
//    void on_pushButton_startGrab_clicked();

//    void on_pushButton_stopGrab_clicked();

//    void on_pushButton_openCamera_clicked();

//    void on_pushButton_openCamera_2_clicked();

//signals:
//    void signMainImage(QImage& image);
//public slots:
//    void showImage(unsigned char* pRgbFrameBuf,int nWidth,int nHeigth,uint64_t MvGvspPixelType);
//private:
//    Ui::HikCameraWidget *ui;
//    CameraHik *     cam = nullptr;
//};

//#endif // HIKCAMERAWIDGET_H
