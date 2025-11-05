#include "widget.h"
#include "ui_widget.h"
#include <QDebug>
#include <QKeyEvent>
Widget::Widget(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::Widget)
{
    ui->setupUi(this);
    //setVisible(false);
}

Widget::~Widget()
{
    delete ui;
}

void Widget::printBarcodeData()
{
    qDebug() << "扫描到的条形码：" << barcodeBuffer;
    emit externalCode(barcodeBuffer);
}

void Widget::keyPressEvent(QKeyEvent *event)
{
    if (event->key() == Qt::Key_Return) {
                printBarcodeData();
                barcodeBuffer.clear();  // 清空缓冲区准备下一次扫描
            } else {
                // 将字符加入条码缓冲区
                barcodeBuffer.append(event->text());
            }
}

