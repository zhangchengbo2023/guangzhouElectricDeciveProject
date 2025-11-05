#include "dataqueuemanager.h"
#include "datamanager.h"
#include "QsLog/QsLog.h"
void DataQueueManager::stop()
{
    queueMutex.lock();
    running = false;
    condition.wakeAll();

    queueMutex.unlock();
    wait();
}

void DataQueueManager::run()
{
    //QLOG_DEBUG()<<"data queue empty,waiting...";
    while(true){
        //QLOG_DEBUG()<<"while(true)...";
        queueMutex.lock();

        //线程运行状态
        if(boxDevQueue.empty() && running){
            //队列空 线程正在运行
            //等待新的任务
            condition.wait(&queueMutex);
            //QLOG_DEBUG()<<"data queue empty,waiting...";
        }
        if(!running){
            //线程停止
            //QLOG_DEBUG()<<"thread quit";
            queueMutex.unlock();
            break;
        }
        if(!boxDevQueue.empty()){
            //QLOG_DEBUG()<<"queue not empty.check data status";
            //查看数据是否就绪
            //DataUnitPtr unit_ptr = dataQueue.head();
            boxDevPtr unit_ptr = boxDevQueue.head();
            if(unit_ptr->externalReady && unit_ptr->internalReady){
                QLOG_DEBUG()<<"data status ready.saving to database";
                //数据完整 弹出
                unit_ptr = boxDevQueue.dequeue();
                queueMutex.unlock();

                //saveToDataBase(*unit_ptr);
                //存入数据表
                addBoxDevList(unit_ptr->packages);
            }else if (unit_ptr->externalReady){
                //数据不完整 继续等待
                //QLOG_DEBUG()<<"external ready ,keep waiting internal...";
                queueMutex.unlock();
                QThread::msleep(1000);
                //condition.wait(&queueMutex);
            } else if(unit_ptr->internalReady){
                //QLOG_DEBUG()<<"internal ready ,keep waiting external...";
                queueMutex.unlock();
                QThread::msleep(1000);
            }

        }else{
            //队列空 等待
            //QLOG_DEBUG()<<"data queue empty.waiting new command.";
            queueMutex.unlock();
            QThread::msleep(1000);
        }

    }

}

void DataQueueManager::saveToDataBase(const DataUnit &data)
{
    DataManager::instance()->insertData(data.externalCode,data.productCode);
    QLOG_DEBUG()<<"save to database,externalCode:"<<data.externalCode<<",internalCode size:"<<data.productCode.size();

}

void DataQueueManager::addBoxDevList(const QList<DevInfo> &devList)
{
    emit saveDevList(devList);
}
