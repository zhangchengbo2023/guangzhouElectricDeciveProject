#ifndef IMAGECODEPROCESSOR_H
#define IMAGECODEPROCESSOR_H

#include <QObject>
#include <QImage>

#include <QDebug>
#include <QtConcurrent/QtConcurrent>
#include <QCoreApplication>
#include "datamanager.h"
class ImageCodeProcessor : public QObject
{
    Q_OBJECT
public:
    explicit ImageCodeProcessor(QObject *parent = nullptr)
        :QObject(parent),isImageReady(false),isBarCodeReady(false){


    }
    void setImage(const QImage &img){
        qDebug()<<"ImageCodeProcessor::setImage";

        this->image = img;
        isImageReady = true;
        checkAndStore();
    }
    void setBarCode(const QString& code){
        qDebug()<<"ImageCodeProcessor::setBarCode";
        //QMutexLocker locker(&mutex);
        this->barCode = code;
        isBarCodeReady = true;
        checkAndStore();
    }
    void  checkAndStore(){

        //就绪
        //使用QtConcurrent::run异步存储 避免阻塞UI界面
        if(isImageReady && isBarCodeReady){
            qDebug()<<"both ready";

//            QtConcurrent::run([this](){

//                            QString filename =  "../BoxIMG/" + this->barCode + ".png";
//                            addBoxInfo(barCode,filename);
                            //qDebug() << "fail name:" << filename;
//                            if (image.save(filename)) {
//                                qDebug() << "Image saved as" << filename;
//                                //存入数据表  外箱码数据  图片存储路径 箱内电表数量
//                                addBoxInfo(barCode,filename);
//                            }
//                        });
            QString filename =  "../BoxIMG/" + this->barCode + ".png";
            emit addBoxInfo(barCode,filename);
            isImageReady = false;
            isBarCodeReady = false;
            //都准备好之后 再检测
            emit halcondetect(barCode);
        }

//        QMutexLocker locker(&mutex);
//        while(!isImageReady || !isBarCodeReady){
//            //没有就绪 等待
//            cond.wait(&mutex);
//        }


//        qDebug()<<"img && code both ready";
//        QString fileName = barCode+".jpg";
//        if(image.save(fileName)){
//            qDebug()<<"image save name:"<<fileName;
//        }
//        isImageReady = false;
//        isBarCodeReady = false;
//        cond.wakeAll();

//        if(isImageReady && isBarCodeReady){
//            QString fileName = barCode+".jpg";
//            if(image.save(fileName)){
//                qDebug()<<"image save name:"<<fileName;
//            }
//            isImageReady = false;
//            isBarCodeReady = false;
//        }
    }
signals:
    void addBoxInfo(const QString& boxCode,const QString& boxImagePath);
    void halcondetect(const QString& boxCode);
private:
    QImage image;//图像数据
    QString barCode;//条码
    bool isImageReady;//图像就绪
    bool isBarCodeReady;//条码

};

#endif // IMAGECODEPROCESSOR_H
