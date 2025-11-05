#ifndef QHIDDEVICE_H
#define QHIDDEVICE_H

#include <QWidget>
#include <QKeyEvent>
#include "QsLog/QsLog.h"
class QHIDdecice : public QWidget{
    Q_OBJECT
public:
    QHIDdecice(QWidget* parent = nullptr);
    ~QHIDdecice();
    void printCodeData(const QString& data){
        qDebug()<<"HID device send data:"<<data;
        emit externalCode(data);
    }
signals:
    void externalCode(const QString& code);
protected:
    virtual void keyPressEvent(QKeyEvent *event) override{
        qDebug()<<"enter keypress Event";
        if (event->key() == Qt::Key_Return) {
                    printCodeData(barcodeBuffer);
                    barcodeBuffer.clear();  // 清空缓冲区准备下一次扫描
                } else {
                    // 将字符加入条码缓冲区
                    barcodeBuffer.append(event->text());
                }
    }
private:
    QString barcodeBuffer;
};

#endif // QHIDDEVICE_H
