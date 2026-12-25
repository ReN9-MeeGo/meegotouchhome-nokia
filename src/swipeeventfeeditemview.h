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
    HQImageWidgetView(MImageWidget *controller) : MImageWidgetView(controller) { }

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
    QGraphicsLinearLayout *createMainLayout();
    QGraphicsLinearLayout *createIconLayout();
    QGraphicsLinearLayout *createContentLayout();
    QGraphicsLinearLayout *createFooterLayout();
    QGraphicsLinearLayout *createImagesLayout();
    int maximumImages() const;
    void setImage(MImageWidget *widget, const QString &image, bool isIcon);
    void updateImages();
    void clearImages();
    void startTimestampTimer();

    SwipeEventFeedItem *controller;      // 0xc
    bool pressed;                        // 0x10
    MImageWidget *icon;                  // 0x14
    MLabel *title;                       // 0x18
    MLabel *body;                        // 0x1c
    MLabel *timestamp;                   // 0x20
    MLabel *footer;                      // 0x24
    MLabel *separator;                   // 0x28
    QGraphicsLinearLayout *imagesLayout; // 0x2c
    QTimer timestampTimer;               // 0x30
    MeeGo::QmTime qmTime;                // 0x48
    bool video;                          // 0x54
    QSize videoImageSize;                // 0x58
    QSize iconSize;                      // 0x60
};

#endif /* SWIPEEVENTFEEDITEMVIEW_H_ */
