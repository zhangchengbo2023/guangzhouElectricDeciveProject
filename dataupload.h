#ifndef DATAUPLOAD_H
#define DATAUPLOAD_H

#include <QObject>
#include <QJsonArray>
#include <QtNetwork/QNetworkAccessManager>
class dataUpload : public QObject
{
    Q_OBJECT
public:
    explicit dataUpload(QObject *parent = nullptr);

signals:
    //发送成功 通知数据库 更新标记
    void updateSentStatus(const QStringList& boxCodes);
    void updateNoNeedStatus(const QStringList& boxCodes);
    void updateImageStatus(const QString& devCode);
public slots:
    void handleSendJson(const QJsonArray& jsonArray,const QStringList& boxCodeList);
    void handleSendImageJson(const QJsonArray& array,const QString& devCode);
private:


    QNetworkAccessManager* netWorkManager;
};

#endif // DATAUPLOAD_H
