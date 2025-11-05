#ifndef WIDGET_H
#define WIDGET_H

#include <QWidget>

QT_BEGIN_NAMESPACE
namespace Ui { class Widget; }
QT_END_NAMESPACE

class Widget : public QWidget
{
    Q_OBJECT

public:
    Widget(QWidget *parent = nullptr);
    ~Widget();
    void printBarcodeData();
signals:
    void externalCode(const QString& data);
protected:
    virtual void keyPressEvent(QKeyEvent *event) override;
private:
    Ui::Widget *ui;
    QString barcodeBuffer;
};
#endif // WIDGET_H
