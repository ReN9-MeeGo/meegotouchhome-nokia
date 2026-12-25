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

    const QString &icon() const;
    void setIcon(const QString &icon);
    const QString &title() const;
    void setTitle(const QString &title);
    const QString &body() const;
    void setBody(const QString &body);
    const QString &sourceName() const;
    void setSourceName(const QString &sourceName);
    const QString &sourceDisplayName() const;
    void setSourceDisplayName(const QString &sourceDisplayName);
    const SwipeEventFeedItemModel::ImageItemList &imageList() const;
    void setImageList(const SwipeEventFeedItemModel::ImageItemList &imageList);
    const QDateTime &timestamp() const;
    void setTimestamp(const QDateTime &timestamp);
    const QString &footer() const;
    void setFooter(const QString &footer);

    //! The remote action to trigger when the item is clicked. Clears the URL.
    const QString &action() const;
    void setAction(const QString &action);
    //! The URL to open when the item is clicked. Overrides the action if it can be opened.
    const QString &url() const;
    void setUrl(const QString &url);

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
    QString action_;                                     // 0x1c
    QSharedPointer<MRemoteAction> remoteAction;          // 0x20
    QString url_;                                        // 0x28
    QSharedPointer<ContentAction::Action> contentAction; // 0x2c
};

typedef QList<SwipeEventFeedItem *> SwipeEventFeedItemList;

#endif /* SWIPEEVENTFEEDITEM_H_ */
