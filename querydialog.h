#ifndef QUERYDIALOG_H
#define QUERYDIALOG_H

#include <QDialog>
#include <QTableWidgetItem>
namespace Ui {
class QueryDialog;
}

class QueryDialog : public QDialog
{
    Q_OBJECT

public:
    explicit QueryDialog(QWidget *parent = nullptr);
    ~QueryDialog();

private slots:
    void on_pushButton_internalSqlQuery_clicked();

    void on_pushButton_externalSqlQuery_clicked();

    void onQueryExecuted(const QList<QStringList> &results);  // 查询结果返回槽函数
    void onErrorOccurred(const QString &errorMessage);  // 错误信号槽函数
    void on_tableWidget_itemDoubleClicked(QTableWidgetItem *item);

    void on_tableWidget_itemClicked(QTableWidgetItem *item);

private:
    Ui::QueryDialog *ui;
};

#endif // QUERYDIALOG_H
