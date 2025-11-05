#ifndef SERIALPORT_H
#define SERIALPORT_H
#include <QObject>
#include <QSerialPort>
#include <QSerialPortInfo>
#include <QDebug>
#include <QByteArray>
#include <QTimer>
#include "QsLog/QsLog.h"
class SerialPortModule : public QObject {
    Q_OBJECT

public:
    SerialPortModule(QObject *parent = nullptr)
        : QObject(parent), serialPort(new QSerialPort(this)) {

        // 连接串口的 readyRead 信号到槽
        connect(serialPort, &QSerialPort::readyRead, this, &SerialPortModule::onReadyRead);

        // 设置一个定时器，用来周期性检查是否有新数据
        dataCheckTimer = new QTimer(this);
        //connect(dataCheckTimer, &QTimer::timeout, this, &SerialPortModule::checkForData);
        //dataCheckTimer->start(1000); // 每1000毫秒检查一次串口数据
        listAvailablePorts();
    }

    ~SerialPortModule() {
        if (serialPort->isOpen()) {
            serialPort->close();
        }
    }
    void listAvailablePorts() {
        QLOG_DEBUG()<<"listAvailablePorts";
        foreach(const QSerialPortInfo &info, QSerialPortInfo::availablePorts()) {
            QLOG_DEBUG() << "Port Name: " << info.portName();
        }
    }
    // 打开指定的串口
    void openSerialPort(const QString &portName, int baudRate = QSerialPort::Baud115200) {
        serialPort->setPortName(portName);
        if (serialPort->open(QIODevice::ReadWrite)) {
            serialPort->setBaudRate(baudRate);
            serialPort->setDataBits(QSerialPort::Data8);
            serialPort->setParity(QSerialPort::NoParity);
            serialPort->setStopBits(QSerialPort::OneStop);
            serialPort->setFlowControl(QSerialPort::NoFlowControl);
            QLOG_DEBUG() << "port open successfully" << portName;
        } else {
            QLOG_DEBUG() << "port open failed" << serialPort->errorString();
        }
    }

    // 关闭串口
    void closeSerialPort() {
        if (serialPort->isOpen()) {
            serialPort->close();
            QLOG_DEBUG() << "port closed";
        }
    }
public slots:
    void onFakeCode(const QString& fake){
        QLOG_DEBUG()<<"onFakeCode"<<fake;
        emit codeDatadetect(fake);
    }
private slots:
    // 读取串口数据
    void onReadyRead() {
        QByteArray data = serialPort->readAll(); // 读取所有数据
        QLOG_DEBUG() << "receive data:" << data;

        // 清空串口缓存
        serialPort->clear();
        emit codeDatadetect(QString::fromUtf8(data));
    }

    // 定时检查是否有新的数据
    void checkForData() {
        if (serialPort->bytesAvailable() > 0) {
            onReadyRead(); // 如果有新数据，调用读取函数
        }
    }

signals:
    void codeDatadetect(const QString& data);
private:
    QSerialPort *serialPort;
    QTimer *dataCheckTimer;
};

#endif // SERIALPORT_H
