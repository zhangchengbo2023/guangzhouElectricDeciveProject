#ifndef QUERYWIDGET_H
#define QUERYWIDGET_H

#include <QWidget>

namespace Ui {
class QueryWidget;
}

class QueryWidget : public QWidget
{
    Q_OBJECT

public:
    explicit QueryWidget(QWidget *parent = nullptr);
    ~QueryWidget();

private slots:
    void on_pushButton_boxSql_2_clicked();

private:
    Ui::QueryWidget *ui;
};

#endif // QUERYWIDGET_H
