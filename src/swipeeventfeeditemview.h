#ifndef SWIPEEVENTFEEDITEMVIEW_H_
#define SWIPEEVENTFEEDITEMVIEW_H_

#include <MImageWidgetView>
#include <MWidgetView>
#include <QSize>
#include <QTimer>
#include <qmtime.h>
#include "swipeeventfeeditemmodel.h"
#include "swipeeventfeeditemstyle.h"

class MImageWidget;
class MLabel;
class QGraphicsLinearLayout;
class SwipeEventFeedItem;

// sizeof 0xc
class HQImageWidgetView : public MImageWidgetView
{
    Q_OBJECT
    M_VIEW(MImageWidgetModel, MImageWidgetStyle)

public:
    HQImageWidgetView(MImageWidget *controller);

protected:
    virtual void drawContents(QPainter *painter, const QStyleOptionGraphicsItem *option) const;
};

// sizeof 0x68
class SwipeEventFeedItemView : public MWidgetView
{
    Q_OBJECT
    M_VIEW(SwipeEventFeedItemModel, SwipeEventFeedItemStyle)

public:
    SwipeEventFeedItemView(SwipeEventFeedItem *controller);
    virtual ~SwipeEventFeedItemView();

signals:
    void clicked();

private slots:
    void formatTimestamp();
    void handleTimeChange(MeeGo::QmTime::WhatChanged what);
    void playClearRelatedItemsFeedback();

protected:
    virtual void mousePressEvent(QGraphicsSceneMouseEvent *event);
    virtual void mouseReleaseEvent(QGraphicsSceneMouseEvent *event);
    virtual void cancelEvent(MCancelEvent *event);
    virtual void updateData(const QList<const char *> &modifications);
    virtual void setupModel();
    virtual void applyStyle();

private:
    SwipeEventFeedItem *controller;      // 0xc
    bool pressed;                        // 0x10
    MImageWidget *icon;                  // 0x14
    MLabel *title;                       // 0x18
    MLabel *body;                        // 0x1c
    MLabel *timestamp;                   // 0x20
    MLabel *footer;                      // 0x24
    MLabel *sourceName;                  // 0x28
    QGraphicsLinearLayout *imagesLayout; // 0x2c
    QTimer timestampTimer;               // 0x30
    MeeGo::QmTime qmTime;                // 0x48
    bool video;                          // 0x54
    QSize largeImageSize;                // 0x58
    QSize smallImageSize;                // 0x60
};

#endif /* SWIPEEVENTFEEDITEMVIEW_H_ */
