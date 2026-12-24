#ifndef SWIPEEVENTFEEDITEM_H_
#define SWIPEEVENTFEEDITEM_H_

#include <MWidgetController>
#include <QList>
#include <QSharedPointer>
#include <contentaction.h>
#include "swipeeventfeeditemmodel.h"

class MRemoteAction;

// sizeof 0x34
class SwipeEventFeedItem : public MWidgetController
{
    Q_OBJECT
    M_CONTROLLER(SwipeEventFeedItem)

public:
    SwipeEventFeedItem(QGraphicsItem *parent = NULL);
    virtual ~SwipeEventFeedItem();

signals:
    void clicked();
    void clearRelatedItemsRequested(SwipeEventFeedItem *item);
    void stopPagedPanningRequested();

private slots:
    void triggerAction();
    void removeEventsActionTriggered();
    void showSettings();

protected:
    virtual void tapAndHoldGestureEvent(QGestureEvent *event, QTapAndHoldGesture *gesture);

private:
    QString action;                                      // 0x1c
    QSharedPointer<MRemoteAction> remoteAction;          // 0x20
    QString url;                                         // 0x28
    QSharedPointer<ContentAction::Action> contentAction; // 0x2c
};

typedef QList<SwipeEventFeedItem *> SwipeEventFeedItemList;

#endif /* SWIPEEVENTFEEDITEM_H_ */
