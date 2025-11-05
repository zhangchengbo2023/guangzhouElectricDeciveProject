#ifndef HIK_CONTROLLER_H
#define HIK_CONTROLLER_H

//#include <QObject>
//#include "HikCamera/CameraHik.h"
//class hik_Controller : public QObject ,public HikImageCallBack
//{
//    Q_OBJECT
//public:
//    static hik_Controller* Instance(){
//        static QMutex mutex;
//        if(!instance){
//            QMutexLocker locker(&mutex);
//            if(!instance){
//                instance = new hik_Controller;
//            }
//        }
//    }

//    virtual void hikImageResult(cv::Mat image) override;
//    void mat2QImage(const cv::Mat &mat,QImage &image);
//signals:
//private:
//    hik_Controller();
//    ~hik_Controller();
//    static hik_Controller* instance;
//};

#endif // HIK_CONTROLLER_H
