#ifndef SWIPEEVENTSVIEW_H_
#define SWIPEEVENTSVIEW_H_

#include <MWidgetView>
#include "swipeeventsmodel.h"
#include "swipeeventsstyle.h"

class NotificationArea;
class SwipeEventFeedArea;
class SwipeEvents;
class SwipePannableViewport;

// sizeof 0x18
class SwipeEventsView : public MWidgetView
{
    Q_OBJECT
    M_VIEW(SwipeEventsModel, SwipeEventsStyle)

public:
    SwipeEventsView(SwipeEvents *controller);
    virtual ~SwipeEventsView();

private slots:
    void resetViewportPosition();
    void launchCalendar();
    void checkEventsViewEmptyState();
    void updateIndicatorVisibility(bool visible);

protected:
    virtual void updateData(const QList<const char *> &modifications);

private:
    SwipePannableViewport *viewport;    // 0xc
    SwipeEventFeedArea *eventFeedArea;  // 0x10
    NotificationArea *notificationArea; // 0x14
};

#endif /* SWIPEEVENTSVIEW_H_ */
