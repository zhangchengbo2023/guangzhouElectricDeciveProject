#include "datamanager.h"
#include <QThreadPool>
#include "QsLog/QsLog.h"
#include <QSqlRecord>
#include "dataupload.h"
DataManager* DataManager::m_instance = nullptr;
DataManager* DataManager::instance()
{
    if (m_instance == nullptr) {
            m_instance = new DataManager();  // 创建单例对象
        }
    return m_instance;
}

void DataManager::getSettings()
{
    QString executableDir = QCoreApplication::applicationDirPath();
    QDir dir(executableDir);
    dir.cdUp();
    QString proDir = dir.absolutePath();
    QString path = proDir + "/files/settingsConf.ini";

    settings = new QSettings(path,QSettings::IniFormat);

}

void DataManager::creatTable()
{
    QSqlQuery query;

    //新建表 上传电表ID 电表所属的外箱ID 电表码1(资产码)  电表码2(局部码)  电表码3(其他码)  电表图存储位置 外箱图存储位置
    //      code_upload   boxID        code_Asset     code_Local      code_other   dev_image_path     box_image_path

    QString createDevSql = R"(
                             CREATE TABLE IF NOT EXISTS devInfo (
                                 id INTEGER PRIMARY KEY AUTOINCREMENT,
                                 dev_code_upload TEXT DEFAULT 'EMPTY',
                                 dev_code_Asset TEXT  DEFAULT 'EMPTY',
                                 dev_code_Local TEXT  DEFAULT 'EMPTY',
                                 dev_code_other TEXT  DEFAULT 'EMPTY',
                                 dev_image_path TEXT  DEFAULT 'EMPTY',
                                 time_string  TEXT,
                                 box_code TEXT
                                 )
                         )";
    if(!query.exec(createDevSql)){
        qDebug()<<"failed to create singleDevInfo table:"<<query.lastError().text();
    }else{
        qDebug()<<"table devinfo created";
    }

    if(!columnExist("devInfo","dev_status")){
        QSqlQuery alterQuery(db);
        alterQuery.exec("ALTER TABLE devInfo ADD COLUMN dev_status TEXT DEFAULT 'UNKNOWN'");
    }


}

void DataManager::creatBoxInfoTable()
{
    QSqlQuery query;
    QString createBoxSql = R"(
                             CREATE TABLE IF NOT EXISTS boxInfo (
                                 id INTEGER PRIMARY KEY AUTOINCREMENT,
                                 box_code TEXT ,
                                 box_image_path TEXT
                             )
                         )";
    if(!query.exec(createBoxSql)){
        qDebug()<<"failed to create extraBoxInfo table:"<<query.lastError().text();
    }else{
        qDebug()<<"table boxinfo created";
    }
}

bool DataManager::columnExist(const QString &tableName, const QString &columnName)
{
    //qDebug()<<"columnExist";
    QSqlQuery query(db);
    query.exec(QString("PRAGMA table_info(%1)").arg(tableName));
    while (query.next()) {
            //qDebug()<<"column name found :"<<query.value(1).toString();
            if (query.value(1).toString() == columnName){
                //qDebug()<<"column name found :"<<columnName;
                return true;
            }
          }
    //qDebug()<<"column name found false:"<<columnName;
    return false;
}



void DataManager::insertData(const QString& groupID, const QStringList& productIDs)
{
    int productCount = productIDs.size();
    QString productIDsStr = productIDs.join(",");//逗号分隔存储
    QString insertTime = QDateTime::currentDateTime().toString("yyyy-MM-dd HH:mm:ss");

    QSqlQuery query(db);
    query.prepare(R"(
                  INSERT INTO devInfo (GroupID, ProductCount, ProductIDs, InsertTime)
                  VALUES (:groupID, :productCount, :productIDs, :insertTime)
              )");
    query.bindValue(":groupID",groupID);
    query.bindValue(":productCount",productCount);
    query.bindValue(":productIDs",productIDsStr);
    query.bindValue(":insertTime",insertTime);

    if(!query.exec()){
        QLOG_DEBUG()<<"failed to insert data:"<<query.lastError().text();
    }else{
        QLOG_DEBUG()<<"data inserted successfully";
    }
}

QString DataManager::queryBoxImagePath(const QString &boxCode)
{
    QSqlQuery query;
            query.prepare("SELECT box_code, ImagePath FROM devInfo WHERE BoxNumber = :boxNumber");
            query.bindValue(":boxNumber", boxCode);
            if (query.exec() && query.next()) {
                        return query.value(0).toString();
                    }
            return QString();
}



void DataManager::queryDataBase(const QString &queryStr)
{
    QSqlQuery query(queryStr);

    if(!query.exec()){

        emit errorOccurred("Error executing query:"+query.lastError().text());
        return;
    }
    QList<QStringList> results;
    int columnCount = query.record().count();
    // 获取查询结果
        while (query.next()) {
            QStringList rowData;
            for (int i = 0; i < columnCount; ++i) {
                rowData.append(query.value(i).toString());
            }
            results.append(rowData);
        }

        emit queryExecuted(results);  // 发射信号，将结果返回
}

void DataManager::insertBoxInfo(const QString &boxCode, const QString boxImagePath)
{
    QLOG_DEBUG()<<"insertBoxInfo：boxCode"<<boxCode<<",boxImagePath:"<<boxImagePath;
    QSqlDatabase::database().transaction();  // 开始事务

    // 插入外箱数据
    QSqlQuery query;
    query.prepare("INSERT INTO boxInfo (box_code, box_image_path) VALUES (?, ?)");
        query.addBindValue(boxCode);
        query.addBindValue(boxImagePath);
    if (!query.exec()) {

        qDebug() << "Insert boxInfo data failed:" << query.lastError();
        QSqlDatabase::database().rollback();
        return;
    }

//    // 为每个箱内单元插入记录，但不插入外箱条码和图片路径
//        for (int i = 0; i < count; ++i) {
//            query.prepare("INSERT INTO devInfo (box_code, dev_code_upload, dev_code_Asset,dev_code_Local,dev_code_other,dev_image_path) VALUES (?, ?, ?, ?, ?, ?)");
//            query.addBindValue(boxCode);   // 外箱条码
//            query.addBindValue("");      // 初始化为NULL或空，稍后更新dev_code_upload
//            query.addBindValue("");      // 初始化为NULL或空，稍后更新dev_code_Asset
//            query.addBindValue("");     // 初始化为NULL或空，稍后更新dev_code_Local
//            query.addBindValue("");     // 初始化为NULL或空，稍后更新dev_code_other
//            query.addBindValue("");     // 初始化为NULL或空，稍后更新dev_image_path

//            if (!query.exec()) {
//                qDebug() << "Insert dev code failed:" << query.lastError();
//                QSqlDatabase::database().rollback();
//                return;
//            }
//        }

    QSqlDatabase::database().commit();  // 提交事务
}

void DataManager::insertDevInfo(const DevInfo &dev)
{
    //获取当前的外箱码
    QString insertTime = QDateTime::currentDateTime().toString("yyyy-MM-dd HH:mm:ss");
    QLOG_DEBUG()<<"devCode max:"<<dev.devCode_Unique;
    if(!dev.devCode_Local.isEmpty()){
        QLOG_DEBUG()<<"devCode10-20:"<<dev.devCode_Local;
    }else if(!dev.devCode_Assert.isEmpty()){
        QLOG_DEBUG()<<"devCode24:"<<dev.devCode_Assert;
    }else if(!dev.devCode_Other.isEmpty()){
        QLOG_DEBUG()<<"devCode0-10:"<<dev.devCode_Other;
    }
    QSqlDatabase::database().transaction();  // 开始事务
    //是否勾选
    QString ifUpload;
    if (!uploadState){
        ifUpload = "NONEED";
    }else{
        ifUpload = "UNKNOWN";
    }
    // 插入外箱数据
    QSqlQuery query;
    query.prepare("INSERT INTO devInfo (box_code, dev_code_upload, dev_code_Asset,dev_code_Local,dev_code_other,dev_image_path,time_string,dev_status) VALUES (?, ?, ?, ?, ?, ?, ?, ?)");
        query.addBindValue(currentboxCode);
        query.addBindValue(dev.devCode_Unique);
        query.addBindValue(dev.devCode_Assert);
        query.addBindValue(dev.devCode_Local);
        query.addBindValue(dev.devCode_Other);
        query.addBindValue(dev.imgPath);
        query.addBindValue(insertTime);
        query.addBindValue(ifUpload);
    if (!query.exec()) {

        QLOG_DEBUG() << "Insert devInfo data failed:" << query.lastError();
        QSqlDatabase::database().rollback();
        return;
    }
    QSqlDatabase::database().commit();  // 提交事务
}

void DataManager::upDateDevInfobyBoxCode(DevInfo &devinfo, const QString &boxCode)
{
    QSqlQuery query;
    query.prepare("UPDATE boxes SET dev_code_upload = ?,dev_code_Asset = ?,dev_code_Local = ?, dev_code_other = ?, dev_image_path = ? WHERE box_id = ? AND dev_code_upload IS NULL LIMIT 1");
     query.addBindValue(devinfo.devCode_Unique);        //作为上传的编号
     query.addBindValue(devinfo.devCode_Assert);    // 资产编号
     query.addBindValue(devinfo.devCode_Local);           // 局部编号
     query.addBindValue(devinfo.devCode_Other);
     query.addBindValue(devinfo.imgPath);
     query.addBindValue(boxCode);

     if (!query.exec()) {
             QLOG_DEBUG() << "Update unit data failed:" << query.lastError();
     }
}

QString DataManager::loadImagetoBase64(const QString &path)
{
    QImage img(path);
    if(img.isNull()){
        //qDebug()<<"failed to load image:"<<path;
        return QString();
    }
    QByteArray byteArray;
    QBuffer buffer(&byteArray);
    buffer.open(QIODevice::WriteOnly);
    img.save(&buffer,"png");

    QString base64 = byteArray.toBase64();
    return base64;
}

void DataManager::onBoxDataInsert(const QString &boxCode, const QString boxImagePath)
{

    currentboxCode = boxCode;
    insertBoxInfo(boxCode,boxImagePath);
}

void DataManager::onDevListInsert(const QList<DevInfo> &devList)
{
    QLOG_DEBUG()<<"insertBoxInfo,boxCode:"<<currentboxCode;
    for(auto dev:devList){
        insertDevInfo(dev);
    }
}

void DataManager::processUpload()
{
    qDebug()<<"processUpload 1";
    QSqlQuery query("SELECT id,box_Code,dev_code_upload FROM devInfo WHERE dev_status = 'UNKNOWN' ORDER BY id");
    int maxBoxCount = 1;
    int boxCounter = 0;
    QMap<QString,QStringList> boxMap;
    QString BoxId;
    while (query.next()) {
        BoxId = query.value(0).toString();
        QString boxCode = query.value(1).toString();
        QString devCode = query.value(2).toString();

        if (!boxMap.contains(boxCode)) {
            if (boxCounter >= maxBoxCount)
                break;
            boxCounter++;
            //QLOG_DEBUG()<<"select size:"<<boxCounter;
        }
        //QLOG_DEBUG()<<"get boxCodeID:"<<BoxId;
        //QLOG_DEBUG()<<"get boxCode:"<<boxCode;
        //QLOG_DEBUG()<<"get devCode:"<<devCode;
        boxMap[boxCode].append(devCode);



    }
    if(boxMap.size() > 0){
        QJsonArray array;
        QStringList boxCodeList;
        for (auto it = boxMap.begin(); it != boxMap.end(); ++it) {
            QString boxCode = it.key();
            boxCodeList << boxCode;

            QJsonObject boxObj;
            boxObj["BOX_ASSET_NO"] = boxCode;
            boxObj["READ_ID"] = BoxId;
            //QLOG_DEBUG()<<"BOX_ASSET_NO:"<<boxCode;
            //QLOG_DEBUG()<<"READ_ID:"<<BoxId;
            QJsonArray equips;
            for (const QString &devCode : it.value()) {
                QJsonObject equip;
                equip["ASSET_NO"] = devCode;
                //QLOG_DEBUG()<<"ASSET_NO:"<<devCode;
                equips.append(equip);
            }

            boxObj["BOX_EQUIPS"] = equips;
            array.append(boxObj);
        }
        emit sendJson(array,boxCodeList);
    }


}

void DataManager::imageUpload()
{
    qDebug()<<"imageUpload 1";
    QSqlQuery query;
    QString sql = R"(
            SELECT
                d1.box_code,
                d1.dev_code_upload,
                d1.dev_image_path,
                (
                    SELECT MAX(d2.id)
                    FROM devInfo d2
                    WHERE d2.box_code = d1.box_code
                ) AS max_id
            FROM
                devInfo d1
            WHERE
                d1.image_status != 'UPLOADED'
            ORDER BY
                d1.id
            LIMIT 1
        )";
    QString boxCode;
    QString devCode;
    QString imagePath;
    QString MaxID;
     if (query.exec(sql)) {
        if (query.next()) {

            boxCode = query.value(0).toString();
            devCode = query.value(1).toString();
            imagePath = query.value(2).toString();
            MaxID = QString::number(query.value(3).toInt());
//            QLOG_DEBUG()<<"get boxCodeID:"<<boxCode;
//            QLOG_DEBUG()<<"get devCode:"<<devCode;
//            QLOG_DEBUG()<<"get devpath:"<<imagePath;
//            QLOG_DEBUG()<<"get box max id:"<<MaxID;


        }else{
            QLOG_DEBUG()<<"sql img not found";
        }
     }
     if(MaxID.isEmpty() || devCode.isEmpty() || imagePath.isEmpty()){
         return;
     }

     //base64
      QString base64 = loadImagetoBase64(imagePath);


      QJsonArray array;
      QJsonObject devObj;

      devObj["READ_ID"] = MaxID;
      devObj["ASSET_NO"] = devCode;
      devObj["BINDING_GRAPHIC"] = base64;
      devObj["PIC_NAME"] = devCode;
      array.append(devObj);
      //QLOG_DEBUG()<<"READ_ID:"<<MaxID;
      //QLOG_DEBUG()<<"ASSET_NO:"<<devCode;
      //QLOG_DEBUG()<<"BINDING_GRAPHIC:"<<base64;
      //QLOG_DEBUG()<<"PIC_NAME:"<<devCode;
      //QLOG_DEBUG()<<"get devpath:"<<imagePath;

      emit sendImageJson(array,devCode);

}

void DataManager::signUpload(const QStringList &boxCodes)
{
    QLOG_DEBUG()<<"recv sign upload box size:"<<boxCodes.size();
    QSqlQuery query(db);
    for(const QString& box: boxCodes){
        query.prepare("UPDATE devInfo SET dev_status = 'UPLOADED' WHERE box_Code = :box");
        query.bindValue(":box",box);
        if(!query.exec()){
            //QLOG_DEBUG()<<"sign upload failed for"<<box<<",err info:"<<query.lastError().text();
            //QLOG_DEBUG()<<"sign upload failed for"<<box<<",err info:"<<query.lastError().text();
        }else{
            //QLOG_DEBUG()<<"sign upload succeed for :"<<box;
        }
    }
}

void DataManager::singNoNeedUpload(const QStringList &boxCodes)
{
    //QLOG_DEBUG()<<"recv sign upload box size:"<<boxCodes.size();
    QSqlQuery query(db);
    for(const QString& box: boxCodes){
        query.prepare("UPDATE devInfo SET dev_status = 'INVALID' WHERE box_Code = :box");
        query.bindValue(":box",box);
        if(!query.exec()){
            //QLOG_DEBUG()<<"sign upload failed for"<<box<<",err info:"<<query.lastError().text();
            //QLOG_DEBUG()<<"sign upload failed for"<<box<<",err info:"<<query.lastError().text();
        }else{
            //QLOG_DEBUG()<<"sign upload succeed for :"<<box;
        }
    }
}

void DataManager::signImageUpload(const QString &devCode)
{
    QLOG_DEBUG()<<"sign dev code image upload:"<<devCode;
    QSqlQuery query(db);
    query.prepare("UPDATE devInfo SET image_status = 'UPLOADED' WHERE box_Code = :box");
    query.bindValue(":box",devCode);
    if(!query.exec()){
        //QLOG_DEBUG()<<"sign upload image failed for"<<devCode<<",err info:"<<query.lastError().text();
        //QLOG_DEBUG()<<"sign upload failed for"<<box<<",err info:"<<query.lastError().text();
    }else{
        //QLOG_DEBUG()<<"sign upload image succeed for :"<<devCode;
    }
}

void DataManager::startUpload()
{
    //开启上传
    QLOG_DEBUG()<<"START UPLOAD";
    QString uploadGap = settings->value("uploadGap").toString();
    QLOG_DEBUG() << "get uploadGap:"<<uploadGap;
    timer->start(uploadGap.toInt()*1000);
    timerImg->start(uploadGap.toInt()*1000);
}

void DataManager::stopUpload()
{
    //结束上传
    QLOG_DEBUG()<<"STOP UPLOAD";

    timer->stop();
    timerImg->stop();
}

void DataManager::onUIstateChanged(int state)
{
    qDebug()<<"recv ui state changed:"<<state;
    uploadState = state;
}


DataManager::DataManager(QObject* parent)
    : QObject(parent)
{
    qDebug()<<"datamanager thread:"<<QThread::currentThreadId();
    db = QSqlDatabase::addDatabase("QSQLITE");
    db.setDatabaseName("productInfo.db");
    if (!db.open()) {

        qDebug() << "Failed to open database:" << db.lastError().text();
        emit errorOccurred("Unable to open database:"+db.lastError().text());
    } else {
        QLOG_DEBUG() << "Database opened successfully.";
    }
    getSettings();
    //另启线程进行上传操作
    netThread = new QThread(this);
    uploader = new dataUpload();
    uploader->moveToThread(netThread);
    connect(this, &DataManager::sendJson, uploader, &dataUpload::handleSendJson,Qt::QueuedConnection);
    connect(uploader, &dataUpload::updateSentStatus, this, &DataManager::signUpload,Qt::QueuedConnection);
    connect(uploader, &dataUpload::updateNoNeedStatus, this, &DataManager::singNoNeedUpload,Qt::QueuedConnection);
    connect(this, &DataManager::sendImageJson, uploader, &dataUpload::handleSendImageJson,Qt::QueuedConnection);
    connect(uploader, &dataUpload::updateImageStatus, this, &DataManager::signImageUpload,Qt::QueuedConnection);
    netThread->start();

    timer = new QTimer(this);
    connect(timer, &QTimer::timeout, this, &DataManager::processUpload);
    //timer->start(5000);
    timerImg = new QTimer(this);
    connect(timerImg, &QTimer::timeout, this, &DataManager::imageUpload);
    //timerImg->start(1000);

    //读取定时上传间隔 单位:s

}

DataManager::~DataManager()
{
    if(db.isOpen()){
        db.close();
    }

    if(netThread && netThread->isRunning()){
        netThread->quit();
        netThread->wait();

        netThread->deleteLater();
        netThread = nullptr;
    }
}
