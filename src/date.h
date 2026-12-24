#ifndef DATE_H_
#define DATE_H_

#include <MLocale>
#include <MStylableWidget>
#include <QScopedPointer>
#include <QTimer>
#include <qmtime.h>
#include "datestyle.h"

class MLabel;

// sizeof 0x50
class Date : public MStylableWidget
{
    Q_OBJECT

public:
    Date(QGraphicsItem *parent = NULL);
    virtual ~Date();

signals:
    void clicked();

private slots:
    void updateDate();

protected:
    virtual void cancelEvent(MCancelEvent *event);
    virtual void mousePressEvent(QGraphicsSceneMouseEvent *event);
    virtual void mouseReleaseEvent(QGraphicsSceneMouseEvent *event);
    virtual void mouseMoveEvent(QGraphicsSceneMouseEvent *event);
    virtual void applyStyle();

private:
    MLabel *dayLabel;               // 0x1c
    MLabel *dateLabel;              // 0x20
    QScopedPointer<MLocale> locale; // 0x24
    QTimer updateTimer;             // 0x28
    MeeGo::QmTime qmTime;           // 0x40
    bool pressed;                   // 0x4c

    // the macro adds a member, which comes last in the target
    M_STYLABLE_WIDGET(DateStyle)
};

#endif /* DATE_H_ */
