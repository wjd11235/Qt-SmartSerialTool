#include "widget.h"
#include "ui_widget.h"

#include <QSerialPortInfo>
#include <QDebug>
#include <QMessageBox>
#include <QFileDialog>
#include <QDateTime>

Widget::Widget(QWidget *parent) :
    QWidget(parent),
    ui(new Ui::Widget)
{
    ui->setupUi(this);
    this->resize(400,200);
    //this->resize(800,400);
    ui->comboBox_boautrate->setCurrentIndex(6);
    ui->comboBox_databit->setCurrentIndex(3);
    serialPort = new QSerialPort(this);
    readCntTotal = 0;
    writeCntTotal = 0;
    serialStatus = false;
    ui->btnSendContext->setEnabled(false);

    connect(serialPort,&QSerialPort::readyRead,this,&Widget::on_serialData_readyRead);
    timer = new QTimer(this);
    connect(timer,&QTimer::timeout,this,&Widget::on_btnSendContext_clicked);
    ui->checkBoxSendInTime->setEnabled(false);
    sysTimer = new QTimer(this);
    connect(sysTimer,&QTimer::timeout,this,&Widget::on_freshTime);
    sysTimer->start(100);
    timeDisplay = false;
    ui->checkBoxHexSend->setEnabled(false);
    ui->checkBoxSendNewLine->setEnabled(false);
    connect(ui->comboBox_serialnum,&MyComboBox::refresh,this,&Widget::on_comboBox_serialnum_clicked);
    on_comboBox_serialnum_clicked();
    ui->labelSendStatus->setText(ui->comboBox_serialnum->currentText() + " Not Open!");
    for(int i = 1;i <= 9;i++)
    {
        QString btnName = QString("pushButton_%1").arg(i);
        QPushButton *btn = findChild<QPushButton *>(btnName);
        if(btn)
        {
            btn->setProperty("btnID",i);
            buttons.append(btn);
            connect(btn,SIGNAL(clicked()),this,SLOT(on_command_button_clicked()));
        }
        QString lineEditName = QString("lineEdit_%1").arg(i);
        QLineEdit *lineEdit = findChild<QLineEdit *>(lineEditName);
        lineEdits.append(lineEdit);
        QString checkBoxName = QString("checkBox_%1").arg(i);
        QCheckBox *checkBox = findChild<QCheckBox *>(checkBoxName);
        checkBoxs.append(checkBox);
    }
    btnCtrlTimer = new QTimer(this);
    connect(btnCtrlTimer,&QTimer::timeout,this,&Widget::btnTimeHandler);
    btnIndex = 0;
}

Widget::~Widget()
{
    delete ui;
}

void Widget::on_btnCloseOrOpenSerial_clicked()
{
    if(!serialStatus)
    {
        serialPort->setPortName(ui->comboBox_serialnum->currentText());
        serialPort->setBaudRate(ui->comboBox_boautrate->currentText().toInt());
        serialPort->setDataBits(QSerialPort::DataBits(ui->comboBox_databit->currentText().toInt()));
        switch (ui->comboBox_jiaoyan->currentIndex()) {
        case 0:
            serialPort->setParity(QSerialPort::NoParity);
            break;
        case 1:
            serialPort->setParity(QSerialPort::EvenParity);
            break;
        case 2:
            serialPort->setParity(QSerialPort::MarkParity);
            break;
        case 3:
            serialPort->setParity(QSerialPort::OddParity);
            break;
        case 4:
            serialPort->setParity(QSerialPort::SpaceParity);
            break;
        default:
            serialPort->setParity(QSerialPort::UnknownParity);
            break;
        }
        switch(ui->comboBox_stopbit->currentIndex()){
        case 0:
            serialPort->setStopBits(QSerialPort::OneStop);
            break;
        case 1:
            serialPort->setStopBits(QSerialPort::OneAndHalfStop);
            break;
        case 2:
            serialPort->setStopBits(QSerialPort::TwoStop);
            break;
        case 3:
            serialPort->setStopBits(QSerialPort::UnknownStopBits);
            break;
        default:
            break;
        }
        if(ui->comboBox_filecon->currentText() == "None")
            serialPort->setFlowControl(QSerialPort::NoFlowControl);
        if(serialPort->open(QIODevice::ReadWrite))
        {
            qDebug()<<"Serial open successful!";
            ui->comboBox_boautrate->setEnabled(false);
            ui->comboBox_databit->setEnabled(false);
            ui->comboBox_filecon->setEnabled(false);
            ui->comboBox_jiaoyan->setEnabled(false);
            ui->comboBox_serialnum->setEnabled(false);
            ui->comboBox_stopbit->setEnabled(false);
            ui->btnCloseOrOpenSerial->setText(tr("关闭串口"));
            ui->btnSendContext->setEnabled(true);
            ui->checkBoxSendInTime->setEnabled(true);
            ui->checkBoxHexSend->setEnabled(true);
            ui->checkBoxSendNewLine->setEnabled(true);
            ui->labelSendStatus->setText(ui->comboBox_serialnum->currentText() + " Open Successed!");
            serialStatus = true;
        }
        else{
            qDebug()<<"Serial open failed!";
            QMessageBox::critical(this,tr("串口打开失败"),tr("打开失败，串口可能被占用或拔出！"),QMessageBox::Ok);
        }
    }
    else{
        serialPort->close();
        qDebug()<<"Serial close successful!";
        serialStatus = false;
        ui->comboBox_boautrate->setEnabled(true);
        ui->comboBox_databit->setEnabled(true);
        ui->comboBox_filecon->setEnabled(true);
        ui->comboBox_jiaoyan->setEnabled(true);
        ui->comboBox_serialnum->setEnabled(true);
        ui->comboBox_stopbit->setEnabled(true);
        ui->btnCloseOrOpenSerial->setText(tr("打开串口"));
        ui->btnSendContext->setEnabled(false);
        ui->checkBoxSendInTime->setEnabled(false);
        ui->checkBoxSendInTime->setCheckState(Qt::Unchecked);
        ui->lineEditTimeEach->setEnabled(true);
        ui->lineEditSendContext->setEnabled(true);
        ui->checkBoxHexSend->setEnabled(false);
        ui->checkBoxSendNewLine->setEnabled(false);
        ui->labelSendStatus->setText(ui->comboBox_serialnum->currentText() + " Close Successed!");
        timer->stop();
    }
}

void Widget::on_btnSendContext_clicked()
{
    int sendCnt = 0;
    const char* sendMsg = ui->lineEditSendContext->text().toLocal8Bit().constData();
    if(ui->checkBoxHexSend->isChecked())
    {
        QByteArray tmp = ui->lineEditSendContext->text().toLocal8Bit();
        if(tmp.size() % 2 != 0)
        {
            ui->labelSendStatus->setText("Error Input!");
            return;
        }
        for(char c : tmp)
        {
            if(!isxdigit(c)){
                ui->labelSendStatus->setText("Error Input!");
                return;
            }
        }
        if(ui->checkBoxSendNewLine->isChecked())
        {
            tmp.append("\r\n");
        }

        QByteArray sendArry = QByteArray::fromHex(tmp);
        sendCnt = serialPort->write(sendArry);
    }
    else{
        if(ui->checkBoxSendNewLine->isChecked())
        {
            QByteArray arrySendData(sendMsg,strlen(sendMsg));
            arrySendData.append("\r\n");
            sendCnt = serialPort->write(arrySendData);
        }
        else{
            sendCnt = serialPort->write(sendMsg);
        }
    }
    if(sendCnt != -1)
    {
        qDebug()<<"Send MSG:"<<sendMsg;
        writeCntTotal += sendCnt;
        ui->labelSendCnt->setText("Sent:" + QString::number(writeCntTotal));
        ui->labelSendStatus->setText("Send OK!");
        if(strcmp(sendMsg,sendBak.toStdString().c_str()) != 0)
        {
            ui->textEditRecord->append(sendMsg);
            sendBak = QString::fromUtf8(sendMsg);
        }
    }
    else{
        ui->labelSendStatus->setText("Send Erro!");
    }
}

void Widget::on_serialData_readyRead()
{
    readMsg = serialPort->readAll();
    if(readMsg != NULL)
    {
        if(ui->checkBoxSwitchLine->isChecked()) readMsg += "\r\n";
        if(ui->checkBoxHexDisplay->isChecked())
        {
            QByteArray tmpArryHex = ui->textEditRev->toPlainText().toUtf8();
            QByteArray tmpHexString =tmpArryHex + readMsg.toUtf8().toHex().toUpper();
            ui->textEditRev->setText(QString::fromUtf8(tmpHexString));
        }
        else{
            if(timeDisplay)
            {
                ui->textEditRev->insertPlainText('[' + myTime + ']' + '\n' + readMsg);
            }
            else{
                ui->textEditRev->insertPlainText(readMsg);
            }
        }
        readCntTotal += readMsg.size();
        ui->labelRevCnt->setText("Received:" + QString::number(readCntTotal));
        ui->textEditRev->moveCursor(QTextCursor::End);
        ui->textEditRev->ensureCursorVisible();

    }
    qDebug()<<"Rev MSG:"<<readMsg;
}

void Widget::on_checkBoxSendInTime_clicked(bool checked)
{
    if(checked)
    {
        timer->start(ui->lineEditTimeEach->text().toInt());
        ui->lineEditTimeEach->setEnabled(false);
        ui->lineEditSendContext->setEnabled(false);
    }
    else{
        timer->stop();
        ui->lineEditTimeEach->setEnabled(true);
        ui->lineEditSendContext->setEnabled(true);
    }
}

void Widget::on_btnRevClear_clicked()
{
    ui->textEditRev->setText("");
}

void Widget::on_btnRevSave_clicked()
{
    QString fileName = QFileDialog::getSaveFileName(this, tr("Save File"),
                                                    "./revData.txt",
                                                    tr("Text (*.txt)"));
    if(fileName != NULL)
    {
        QFile file(fileName);
        if (!file.open(QIODevice::WriteOnly | QIODevice::Text))
            return;

        QTextStream out(&file);
        out << ui->textEditRev->toPlainText();
        file.close();
    }
}

void Widget::getSysTime()
{
    QDateTime currentTime = QDateTime::currentDateTime();
    QDate date = currentTime.date();
    QTime time = currentTime.time();
    int year = date.year();
    int month = date.month();
    int day = date.day();
    int hour = time.hour();
    int minute = time.minute();
    int second = time.second();
    myTime = QString("%1-%2-%3 %4-%5-%6")
            .arg(year,2,10,QChar('0')).arg(month,2,10,QChar('0')).arg(day,2,10,QChar('0'))
            .arg(hour,2,10,QChar('0')).arg(minute,2,10,QChar('0')).arg(second,2,10,QChar('0'));
}

void Widget::on_freshTime()
{
    getSysTime();
    ui->labelCurrentTime->setText(myTime);
}

void Widget::on_checkBoxHexDisplay_clicked(bool checked)
{
    if(checked)
    {
        QString tmpString = ui->textEditRev->toPlainText();
        QByteArray tmpByteHex = tmpString.toUtf8().toHex();
//        QByteArray tmpByteHex = tmpByte.toHex();
        tmpString = QString::fromUtf8(tmpByteHex);
        QString lastShow;
        for(int i = 0;i<tmpString.size();i+=2)
        {
            lastShow += tmpString.mid(i,2) + " ";
        }
        ui->textEditRev->setText(lastShow.toUpper());
    }
    else{
        QString tmpByte = ui->textEditRev->toPlainText();
        QByteArray tmpByteHex = tmpByte.toUtf8();
        QByteArray tmpByteString = tmpByteHex.fromHex(tmpByteHex);
        ui->textEditRev->setText(QString::fromUtf8(tmpByteString));
    }
    ui->textEditRev->moveCursor(QTextCursor::End);
    ui->textEditRev->ensureCursorVisible();
}

void Widget::on_checkBoxRevTime_clicked(bool checked)
{
    if(checked)
    {
        //ui->textEditRev->append('[' + myTime + ']' + '\n' + readMsg);
        timeDisplay = true;
    }
    else{
        timeDisplay = false;
    }
}

void Widget::on_btnHideTable_clicked(bool checked)
{
    if(checked)
    {
        ui->btnHideTable->setText("扩展面板");
        ui->groupBoxTexts->hide();
    }
    else{
        ui->btnHideTable->setText("隐藏面板");
        ui->groupBoxTexts->show();
    }
}

void Widget::on_btnHideHistory_clicked(bool checked)
{
    if(checked)
    {
        ui->btnHideHistory->setText("扩展历史");
        ui->groupBoxSend->hide();
    }
    else{
        ui->btnHideHistory->setText("隐藏历史");
        ui->groupBoxSend->show();
    }
}

void Widget::on_comboBox_serialnum_clicked()
{
    ui->comboBox_serialnum->clear();
    QList<QSerialPortInfo> serialList = QSerialPortInfo::availablePorts();
    for(QSerialPortInfo serialport : serialList)
    {
        ui->comboBox_serialnum->addItem(serialport.portName());
        qDebug()<<serialport.portName();
    }
    ui->labelSendStatus->setText("COM Refreshed!");
}

void Widget::on_command_button_clicked()
{
    QPushButton *btn = qobject_cast<QPushButton *>(sender());
    if(btn)
    {
        int ID = btn->property("btnID").toInt();
        QString checkBoxName = QString("checkBox_%1").arg(ID);
        QCheckBox *checkBox = findChild<QCheckBox *>(checkBoxName);
        if(checkBox)
            ui->checkBoxHexSend->setChecked(checkBox->isChecked());
        QString lineEditName = QString("lineEdit_%1").arg(ID);
        QLineEdit *lineEdit = findChild<QLineEdit *>(lineEditName);
        if(lineEdit)
            if(lineEdit->text().size() <= 0)
                return;
        ui->lineEditSendContext->setText(lineEdit->text());
        on_btnSendContext_clicked();

    }
}

void Widget::btnTimeHandler()
{
    qDebug()<<"Handler"<<checkValidTextsNum();
    if(btnIndex < checkValidTextsNum())
    {
        QPushButton *btnTmp = buttons[btnIndex];
        emit btnTmp->clicked();
        btnIndex++;
    }
    else{
        btnIndex = 1;
        QString checkBoxName = QString("checkBox_1");
        QCheckBox *checkBox = findChild<QCheckBox *>(checkBoxName);
        if(checkBox)
            ui->checkBoxHexSend->setChecked(checkBox->isChecked());
        QString lineEditName = QString("lineEdit_1");
        QLineEdit *lineEdit = findChild<QLineEdit *>(lineEditName);
        ui->lineEditSendContext->setText(lineEdit->text());
        on_btnSendContext_clicked();
    }
}

void Widget::on_checkBox_Send_clicked(bool checked)
{
    if(checked)
    {
        btnIndex = 0;
        btnCtrlTimer->start(ui->spinBox->text().toUInt());
        ui->spinBox->setEnabled(false);
    }
    else{
        btnCtrlTimer->stop();
        ui->spinBox->setEnabled(true);
    }
}

int Widget::checkValidTextsNum()
{
    int num = 0;
    for(int i = 1;i <= 9;i++)
    {
        QString lineEditName = QString("lineEdit_%1").arg(i);
        QLineEdit *lineEdit = findChild<QLineEdit *>(lineEditName);
        if (!lineEdit) {
            qWarning() << "控件" << lineEditName << "未找到！";
            return num;  // 控件不存在视为“无效”，返回当前计数
        }
        if(lineEdit->text().isEmpty())
            return num;
        num++;
    }
    return num;
}

void Widget::on_btnInit_clicked()
{
    QMessageBox msgBox;
    msgBox.setIcon(QMessageBox::Question);
    msgBox.setText("重置列表不可逆，确认是否重置？");
    msgBox.setWindowTitle("提示");
    QPushButton *yesButton = msgBox.addButton("是",QMessageBox::YesRole);
    QPushButton *noButton = msgBox.addButton("否",QMessageBox::NoRole);
    msgBox.exec();
    if(msgBox.clickedButton() == yesButton)
    {
        qDebug()<<"yesButton";
        for(int i = 0;i<lineEdits.size();i++)
        {
            lineEdits[i]->clear();
            checkBoxs[i]->setChecked(false);
        }
    }
    if(msgBox.clickedButton() == noButton)
    {
        qDebug()<<"noButton";
    }

}

void Widget::on_btnSave_clicked()
{
    QString fileName = QFileDialog::getSaveFileName(this, tr("Save File"),
                                 "../command.txt",
                                 tr("Texts (*.txt)"));
    QFile file(fileName);
    if(!file.open(QIODevice::WriteOnly | QIODevice::Text))
        return;
    QTextStream out(&file);
    for(int i = 0;i<lineEdits.size();i++)
    {
        out<<checkBoxs[i]->isChecked()<<","<<lineEdits[i]->text()<<"\n";
    }
    file.close();
}

void Widget::on_btnLoad_clicked()
{
    QString fileName = QFileDialog::getOpenFileName(this, tr("Open File"),
                                 "../",
                                 tr("Texts (*.txt)"));
    QFile file(fileName);
    if(!file.open(QIODevice::ReadOnly | QIODevice::Text))
        return;
    QTextStream in(&file);
    int i = 0;
    while (!in.atEnd() && i <= 9) {
        QString line = in.readLine();
        QStringList content = line.split(",");
        if(content.count() == 2){
            checkBoxs[i]->setChecked(content[0].toInt());
            lineEdits[i]->setText(content[1]);
        }
        i++;
    }
}
