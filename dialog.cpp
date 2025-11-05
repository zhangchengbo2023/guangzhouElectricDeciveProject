#include "dialog.h"

#include <QVBoxLayout>

Dialog::Dialog(QWidget *parent)
    : QDialog(parent),listWidget(new QListWidget(this))
{
    setWindowTitle("data viewer");
    resize(400,300);
    QVBoxLayout* layout = new QVBoxLayout(this);
    layout->addWidget(listWidget);
}

void Dialog::setData(const QStringList &dataList)
{
    cacheData = dataList;
}

void Dialog::showData()
{
   //刷新控件显示条目
    listWidget->clear();
    listWidget->addItems(cacheData);
}

void Dialog::showEvent(QShowEvent *event)
{
    QDialog::showEvent(event);
    showData();
}
