#include "eventfeeditemanimation.h"
#include <MWidgetController>
#include <QPropertyAnimation>

EventFeedItemAnimation::EventFeedItemAnimation(QObject *parent) :
    WidgetScaleAnimation(parent),
    opacityAnimation(new QPropertyAnimation)
{
    opacityAnimation->setPropertyName("opacity");
    addAnimation(opacityAnimation);
}

void EventFeedItemAnimation::setTargetWidget(MWidgetController *widget)
{
    WidgetScaleAnimation::setTargetWidget(widget);
    opacityAnimation->setTargetObject(widget);
}

void EventFeedItemAnimation::restoreTargetWidgetState()
{
    WidgetScaleAnimation::restoreTargetWidgetState();
    if (targetWidget()) {
        targetWidget()->setOpacity(1.0f);
    }
}

void EventFeedItemAnimation::updateState(QAbstractAnimation::State newState, QAbstractAnimation::State oldState)
{
    if (oldState == Stopped && newState == Running) {
        if (transitionDirection == In) {
            opacityAnimation->setStartValue(style()->opacity());
            opacityAnimation->setEndValue(1.0f);
        } else {
            opacityAnimation->setStartValue(1.0f);
            opacityAnimation->setEndValue(style()->opacity());
        }
        opacityAnimation->setEasingCurve(style()->easingCurve());
        opacityAnimation->setDuration(style()->duration());
    }
    WidgetScaleAnimation::updateState(newState, oldState);
}
