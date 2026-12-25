#ifndef WIDGETSCALEANIMATION_H_
#define WIDGETSCALEANIMATION_H_

#include <MAbstractWidgetAnimation>
#include "widgetscaleanimationstyle.h"

class QPropertyAnimation;

// sizeof 0x14
class WidgetScaleAnimation : public MAbstractWidgetAnimation
{
    Q_OBJECT
    M_ANIMATION_GROUP(WidgetScaleAnimationStyle)

public:
    WidgetScaleAnimation(QObject *parent = NULL);
    virtual ~WidgetScaleAnimation();
    virtual void restoreTargetWidgetState();
    virtual void setTransitionDirection(MAbstractWidgetAnimation::TransitionDirection direction);
    virtual void setTargetWidget(MWidgetController *widget);

protected slots:
    void updateTargetTransformOriginPoint();

protected:
    virtual void updateState(QAbstractAnimation::State newState, QAbstractAnimation::State oldState);

protected:
    QPropertyAnimation *scaleAnimation;      // 0xc
    TransitionDirection transitionDirection; // 0x10
};

#endif /* WIDGETSCALEANIMATION_H_ */
