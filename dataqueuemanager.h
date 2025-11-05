#ifndef DATAQUEUEMANAGER_H
#define DATAQUEUEMANAGER_H
#include <QThread>
#include <QQueue>
#include <QMutex>
#include <QWaitCondition>
//DevInfo
struct DevInfo{
    QString devCode_Unique;//  如果只有一个码
    QString devCode_Assert;//多个电表条码  资产码
    QString devCode_Local;//多个电表条码  局部编码
    QString devCode_Other;//多个电表条码  其他编码
    QString imgPath;//图片路径
};
struct BoxInfo{
    QString BoxCode;
    QString BoxImagePath;
    QList<DevInfo> packages;//若干个电表单元
    bool externalReady = false;//外箱条码就绪
    bool internalReady = false;//所有电表码就绪
};

struct DataUnit{
    QString externalCode;
    QStringList productCode;
    bool externalReady = false;
    bool internalReady = false;
};
using DataUnitPtr = QSharedPointer<DataUnit>;
using boxDevPtr = QSharedPointer<BoxInfo>;
class DataQueueManager : public QThread
{
    Q_OBJECT
public:
    DataQueueManager(QQueue<boxDevPtr>& queue,QMutex& mutex,QWaitCondition&  condition,QObject* parent = nullptr)
        : QThread(parent),boxDevQueue(queue),queueMutex(mutex),condition(condition),running(true){}
    ~DataQueueManager(){

    }
    void stop();
signals:
    void saveDevList(const QList<DevInfo>& devList);
protected:
    void run() override;
private:
    void saveToDataBase(const DataUnit& data);

    void addBoxDevList(const QList<DevInfo>& devList);
    //QQueue<DataUnitPtr>& dataQueue;
    QQueue<boxDevPtr>& boxDevQueue;
    QMutex& queueMutex;
    QWaitCondition& condition;
    std::atomic<int> running;
};

#endif // DATAQUEUEMANAGER_H
