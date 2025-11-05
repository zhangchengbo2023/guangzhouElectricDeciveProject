#include "querydialog.h"
#include "ui_querydialog.h"
#include <QSqlQuery>
#include "datamanager.h"
#include <QSqlRecord>
QueryDialog::QueryDialog(QWidget *parent) :
    QDialog(parent),
    ui(new Ui::QueryDialog)
{
    ui->setupUi(this);
    setWindowTitle("数据查询");
    connect(DataManager::instance(), &DataManager::queryExecuted, this, &QueryDialog::onQueryExecuted);
    connect(DataManager::instance(), &DataManager::errorOccurred, this, &QueryDialog::onErrorOccurred);
    showMaximized();
}

QueryDialog::~QueryDialog()
{
    delete ui;
}



void QueryDialog::on_pushButton_internalSqlQuery_clicked()
{
    QString filter = ui->lineEdit_devCode->text().trimmed();
    ui->label_4->setText(filter);
    QString sql = QString("SELECT * FROM devInfo where dev_code_upload = '%1'").arg(filter);
    qDebug()<<"query sql:"<<sql;
    DataManager::instance()->queryDataBase(sql);
}

void QueryDialog::on_pushButton_externalSqlQuery_clicked()
{
//    QString filter = ui->lineEdit_boxCode->text().trimmed();
//    ui->label_4->setText(filter);
//    QString sql = QString("SELECT * FROM boxInfo where box_code = '%1'").arg(filter);
//    qDebug()<<"query sql:"<<sql;
//    DataManager::instance()->queryDataBase(sql);

    //测试数据库筛选
    DataManager::instance()->processUpload();
}

void QueryDialog::onQueryExecuted(const QList<QStringList> &results)
{
    ui->tableWidget->clear();  // 清空现有表格内容
        ui->tableWidget->setRowCount(0);  // 重置行数

        if (results.isEmpty()) {
            QMessageBox::information(this, "No Results", "No data found for the query.");
            return;
        }

        // 设置表格列数
        int columnCount = results.first().size();
        ui->tableWidget->setColumnCount(columnCount);

        // 填充表格内容
        for (int row = 0; row < results.size(); ++row) {
            ui->tableWidget->insertRow(row);
            for (int col = 0; col < columnCount; ++col) {
                ui->tableWidget->setItem(row, col, new QTableWidgetItem(results[row][col]));
            }
        }

        // 设置表格头部
        QStringList headers;
        for (int col = 0; col < columnCount+1; ++col) {
            //headers.append(QString("Column %1").arg(col + 1));
            switch (col) {
            case 1:
                headers.append(QString("编号"));
            break;
            case 2:
                headers.append(QString("上传编码"));
            break;
            case 3:
                headers.append(QString("资产编码"));
            break;
            case 4:
                headers.append(QString("局部编码"));
            break;
            case 5:
                headers.append(QString("其他编码"));
            break;
            case 6:
                headers.append(QString("图片路径"));
            break;
            case 7:
                headers.append(QString("外箱编号"));
            break;



            }
        }
        ui->tableWidget->setHorizontalHeaderLabels(headers);

        ui->tableWidget->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
        ui->tableWidget->resizeRowsToContents();
}

void QueryDialog::onErrorOccurred(const QString &errorMessage)
{
    QMessageBox::critical(this, "Error", errorMessage);  // 弹出错误信息
}

void QueryDialog::on_tableWidget_itemDoubleClicked(QTableWidgetItem *item)
{


}

void QueryDialog::on_tableWidget_itemClicked(QTableWidgetItem *item)
{
    //单击预览图片
    QString imagePath = item->text(); // 获取图片路径
    qDebug() << "double Clicked item with path:" << imagePath;

    QPixmap pixmap(imagePath);
    if (pixmap.isNull()) {
        return;
    }
    ui->label_image->setPixmap(pixmap.scaled(ui->label_image->size(), Qt::KeepAspectRatio, Qt::SmoothTransformation));
}
