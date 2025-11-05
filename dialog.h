#ifndef DIALOG_H
#define DIALOG_H

#include <QDialog>
#include <QListWidget>
#include <QStringList>
class Dialog : public QDialog
{
    Q_OBJECT
public:
    explicit Dialog(QWidget* parent = nullptr);
    void setData(const QStringList& dataList);
    void showData();//每次刷新数据后 重新绘制显示条目
protected:
    void showEvent(QShowEvent *event) override;
private:
    QListWidget* listWidget;
    QStringList cacheData;//用于缓存数据
};

#endif // DIALOG_H
