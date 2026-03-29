#ifndef MYCOMBOBOX_H
#define MYCOMBOBOX_H

#include <QWidget>
#include <QComboBox>
#include <QMouseEvent>

class MyComboBox : public QComboBox
{
    Q_OBJECT

public:
    MyComboBox(QWidget *parent);
protected:
    virtual void mousePressEvent(QMouseEvent *e)
    {
        if(e->button() == Qt::LeftButton){
            emit refresh();
        }
        QComboBox::mousePressEvent(e);
    }
signals:
    void refresh();
};

#endif // MYCOMBOBOX_H
