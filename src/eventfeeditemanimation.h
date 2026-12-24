#ifndef EVENTFEEDITEMANIMATION_H_
#define EVENTFEEDITEMANIMATION_H_

#include "eventfeeditemanimationstyle.h"
#include "widgetscaleanimation.h"

// sizeof 0x18
class EventFeedItemAnimation : public WidgetScaleAnimation
{
    Q_OBJECT
    M_ANIMATION_GROUP(EventFeedItemAnimationStyle)

public:
    EventFeedItemAnimation(QObject *parent = NULL);
    virtual void restoreTargetWidgetState();
    virtual void setTargetWidget(MWidgetController *widget);

protected:
    virtual void updateState(QAbstractAnimation::State newState, QAbstractAnimation::State oldState);

private:
    QPropertyAnimation *opacityAnimation; // 0x14
};

#endif /* EVENTFEEDITEMANIMATION_H_ */
