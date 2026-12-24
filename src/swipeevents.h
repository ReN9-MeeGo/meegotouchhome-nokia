#ifndef SWIPEEVENTS_H_
#define SWIPEEVENTS_H_

#include <MWidgetController>
#include "swipeeventsmodel.h"
#include "swipepage.h"

// sizeof 0x20
class SwipeEvents : public MWidgetController, public SwipePage
{
    Q_OBJECT
    M_CONTROLLER(SwipeEvents)

public:
    SwipeEvents(QGraphicsItem *parent = NULL);
    virtual ~SwipeEvents();
    virtual void setVisible(bool visible);
    virtual void setPositionIndicatorVisible(bool visible);
    virtual void resetPosition();

signals:
    void resetPositionRequested();
};

#endif /* SWIPEEVENTS_H_ */
