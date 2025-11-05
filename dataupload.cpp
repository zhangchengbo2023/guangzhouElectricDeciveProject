#include "dataupload.h"
#include <QtNetwork/QNetworkReply>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonParseError>
#include <QThread>
#include "QsLog/QsLog.h"
dataUpload::dataUpload(QObject *parent) : QObject(parent),
    netWorkManager(new QNetworkAccessManager(this))
{
    //qDebug()<<"dataUpload thread:"<<QThread::currentThreadId();
}

void dataUpload::handleSendJson(const QJsonArray &jsonObj,const QStringList& boxCodeList)
{


    //qDebug()<<"handleSendJson thread:"<<QThread::currentThreadId();
    //QLOG_DEBUG()<<"recv boxlist size:"<<boxCodeList.size();
    QNetworkRequest request(QUrl("http://10.124.48.181:9000/ams-server/businessSystem/appTaskController/syncBoxEquipBindingInfo"));
    request.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");
    request.setRawHeader("externalZzToken", "sdfwetjkalkdtgjl42fask");
    QJsonDocument doc(jsonObj);
    QByteArray data = doc.toJson();
    QNetworkReply *reply = netWorkManager->post(request, data);

    connect(reply, &QNetworkReply::finished, [reply, boxCodeList, jsonObj,this]() {
            QByteArray respData = reply->readAll();
            reply->deleteLater();

            QJsonParseError err;
            QJsonDocument respDoc = QJsonDocument::fromJson(respData, &err);

            if (err.error == QJsonParseError::NoError && respDoc.isObject()) {
                        QJsonObject obj = respDoc.object();

                        if (obj["RESULT"].toString() == "1") {
                            //QLOG_DEBUG() << "Upload success.";

                            QJsonObject obj_source = jsonObj.first().toObject();
                            if (obj_source.contains("BOX_ASSET_NO") && obj_source["BOX_ASSET_NO"].isString()) {
                                    QString boxAssetNo = obj_source["BOX_ASSET_NO"].toString();
                                    //QLOG_DEBUG() << "UPLOAD BOX_ASSET_NO:" << boxAssetNo;
                                    QLOG_DEBUG()<<QStringLiteral("UPLOAD SUCCESS,BOX_NO:")<<boxAssetNo;
                                }

                            // 解析内层的 equips 数组
                                if (obj_source.contains("BOX_EQUIPS") && obj_source["BOX_EQUIPS"].isArray()) {
                                    QJsonArray equipsArray = obj_source["BOX_EQUIPS"].toArray();

                                    // 遍历 equips 数组中的每一个设备
                                    for (const QJsonValue &equipValue : equipsArray) {
                                        QJsonObject equipObj = equipValue.toObject();
                                        if (equipObj.contains("ASSET_NO") && equipObj["ASSET_NO"].isString()) {
                                            QString assetNo = equipObj["ASSET_NO"].toString();
                                            //QLOG_DEBUG() << "  UPLOAD ASSET_NO:" << assetNo;
                                            QLOG_DEBUG()<<QStringLiteral("UPLOAD SUCCESS,DEV_NO:")<<assetNo;
                                        }
                                    }
                                }
                            emit updateSentStatus(boxCodeList);
                            //日志输出jsonObj
                        } else {
                            //emit updateNoNeedStatus(boxCodeList);
                            QLOG_DEBUG() << "Upload failed:" << obj["ERR_MSG"].toString();
                        }
            }else{
                  QLOG_DEBUG() << "Invalid response format:" << respData;
            }
        });
    //QLOG_DEBUG()<<"recv boxlist size:"<<boxCodeList.size();
    //emit updateSentStatus(boxCodeList);
}

void dataUpload::handleSendImageJson(const QJsonArray &array, const QString &devCode)
{
    //qDebug()<<"handleSendJson thread:"<<QThread::currentThreadId();
    //QLOG_DEBUG()<<"recv boxlist size:"<<boxCodeList.size();
    QNetworkRequest request(QUrl("http://10.124.48.181:9000/ams-server/businessSystem/appTaskController/syncBindingGraphic"));
    request.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");
    request.setRawHeader("externalZzToken", "sdfwetjkalkdtgjl42fask");
    QJsonDocument doc(array);
    QByteArray data = doc.toJson();
    QNetworkReply *reply = netWorkManager->post(request, data);

    connect(reply, &QNetworkReply::finished, [reply, devCode, this]() {
            QByteArray respData = reply->readAll();
            reply->deleteLater();

            QJsonParseError err;
            QJsonDocument respDoc = QJsonDocument::fromJson(respData, &err);

            if (err.error == QJsonParseError::NoError && respDoc.isObject()) {
                        QJsonObject obj = respDoc.object();
                        if (obj["RESULT"].toString() == "1") {
                            QLOG_DEBUG() << "Upload image success.";
                            emit updateImageStatus(devCode);
                        } else {
                            QLOG_DEBUG() << "Upload image failed:" << obj["ERR_MSG"].toString();
                        }
            }else{
                  QLOG_DEBUG() << "Image Invalid response format:" << respData;
            }
        });

}
