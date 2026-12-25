#include "widgetscaleanimation.h"
#include <MWidgetController>
#include <QPropertyAnimation>

WidgetScaleAnimation::WidgetScaleAnimation(QObject *parent) :
    MAbstractWidgetAnimation(parent),
    transitionDirection(In)
{
    scaleAnimation = new QPropertyAnimation;
    scaleAnimation->setPropertyName("scale");
    addAnimation(scaleAnimation);
}

WidgetScaleAnimation::~WidgetScaleAnimation()
{
}

void WidgetScaleAnimation::setTargetWidget(MWidgetController *widget)
{
    if (targetWidget() != NULL) {
        // The slot name is wrong in the original too
        disconnect(targetWidget(), SIGNAL(geometryChanged()), this, SLOT(updateTargetTransformOrigin()));
    }

    MAbstractWidgetAnimation::setTargetWidget(widget);
    scaleAnimation->setTargetObject(targetWidget());
    updateTargetTransformOriginPoint();
    connect(widget, SIGNAL(geometryChanged()), this, SLOT(updateTargetTransformOriginPoint()));
}

void WidgetScaleAnimation::updateTargetTransformOriginPoint()
{
    targetWidget()->setTransformOriginPoint(targetWidget()->geometry().width() / 2, targetWidget()->geometry().height() / 2);
}

void WidgetScaleAnimation::restoreTargetWidgetState()
{
    if (targetWidget() != NULL) {
        targetWidget()->setScale(1.0);
    }
}

void WidgetScaleAnimation::setTransitionDirection(MAbstractWidgetAnimation::TransitionDirection direction)
{
    transitionDirection = direction;
    if (direction == In) {
        style().setObjectName("In");
    } else {
        style().setObjectName("Out");
    }
}

void WidgetScaleAnimation::updateState(QAbstractAnimation::State newState, QAbstractAnimation::State oldState)
{
    if (oldState == Stopped && newState == Running) {
        if (transitionDirection == In) {
            scaleAnimation->setStartValue(style()->scale());
            scaleAnimation->setEndValue(1.0);
        } else {
            scaleAnimation->setStartValue(1.0);
            scaleAnimation->setEndValue(style()->scale());
        }
        scaleAnimation->setEasingCurve(style()->easingCurve());
        scaleAnimation->setDuration(style()->duration());
    } else if (newState == Stopped) {
        restoreTargetWidgetState();
    }
    MAbstractWidgetAnimation::updateState(newState, oldState);
}
