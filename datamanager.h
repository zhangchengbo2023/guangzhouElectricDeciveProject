#ifndef DATAMANAGER_H
#define DATAMANAGER_H
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QSqlError>
#include <QDateTime>
#include <QDebug>
#include <QMutex>
#include "dataqueuemanager.h"
#include "imagecodeprocessor.h"
#include <QtNetwork/QNetworkAccessManager>
#include <QJsonObject>
#include "dataupload.h"
#include <QThread>
#include <QTimer>
#include <QSettings>
class DataManager : public QObject
{
    Q_OBJECT
public:
    static DataManager* instance();

    void getSettings();
    void creatTable();
    void creatBoxInfoTable();
    bool columnExist(const QString& tableName,const QString& columnName);//查询列是否存在
    void insertData(const QString& groupID,const QStringList &productIDs);//一个外箱条码  一系列电表条码

    QString queryBoxImagePath(const QString& boxCode);//查询外箱图片存储路径
    void queryDataBase(const QString &queryStr);//查询
    void insertBoxInfo(const QString& boxCode,const QString boxImagePath);//插入一条外箱条码和整箱图片的记录
    void insertDevInfo(const DevInfo& dev);

    void upDateDevInfobyBoxCode(DevInfo& devinfo,const QString& boxCode);//根据指定的外箱条码 更新一个电表的信息

    QString loadImagetoBase64(const QString& path);
signals:
    void queryExecuted(const QList<QStringList> &results);//查询结果
    void errorOccurred(const QString& errMsg);//查询报错
    void sendJson(const QJsonArray& jsonArray,const QStringList& boxCodeList);
    void sendImageJson(const QJsonArray,const QString& devCode);
public slots:
    void onBoxDataInsert(const QString& boxCode,const QString boxImagePath);
    void onDevListInsert(const QList<DevInfo>& devList);

    void processUpload();
    void imageUpload();
    void signUpload(const QStringList& boxCodes);//标记上传结果
    void singNoNeedUpload(const QStringList& boxCodes);//不需要的数据
    void signImageUpload(const QString& devCode);
    void startUpload();
    void stopUpload();
    void onUIstateChanged(int state);
private:

    explicit DataManager(QObject* parent = nullptr);
    ~DataManager();
    QSqlDatabase db;
    static DataManager* m_instance;
    QString currentboxCode;//获取到外箱条码时保存  使用这个条码为电表新增数据
    dataUpload* uploader= nullptr;
    QThread* netThread = nullptr;
    QSettings* settings;
    QTimer *timer;
    QTimer *timerImg;
    int uploadState = 0;
};



#endif // DATAMANAGER_H
