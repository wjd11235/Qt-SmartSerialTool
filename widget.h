#ifndef WIDGET_H
#define WIDGET_H

#include <QPushButton>
#include <QSerialPort>
#include <QTimer>
#include <QWidget>
#include <QCheckBox>
// #include "mycombobox.h"
#include <QLineEdit>


namespace Ui {
class Widget;
}

class Widget : public QWidget
{
    Q_OBJECT

public:
    explicit Widget(QWidget *parent = 0);
    ~Widget();

private slots:
    void on_btnCloseOrOpenSerial_clicked();

    void on_btnSendContext_clicked();

    void on_serialData_readyRead();

    void on_checkBoxSendInTime_clicked(bool checked);

    void on_btnRevClear_clicked();

    void on_btnRevSave_clicked();
    void getSysTime();
    void on_freshTime();

    void on_checkBoxHexDisplay_clicked(bool checked);

    void on_checkBoxRevTime_clicked(bool checked);

    void on_btnHideTable_clicked(bool checked);

    void on_btnHideHistory_clicked(bool checked);

    void on_comboBox_serialnum_clicked();

    void on_command_button_clicked();

    void btnTimeHandler();

    void on_checkBox_Send_clicked(bool checked);

    int checkValidTextsNum();

    void on_btnInit_clicked();

    void on_btnSave_clicked();

    void on_btnLoad_clicked();

private:
    Ui::Widget *ui;
    QSerialPort *serialPort;
    int writeCntTotal;
    int readCntTotal;
    QString sendBak;
    bool serialStatus;
    QTimer *timer;
    QTimer *sysTimer;
    QTimer *btnCtrlTimer;
    QString myTime;
    QString readMsg;
    bool timeDisplay;
    QList<QPushButton *> buttons;
    QList<QLineEdit *> lineEdits;
    QList<QCheckBox *> checkBoxs;
    int btnIndex;
};

#endif // WIDGET_H
