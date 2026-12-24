#ifndef SWIPESWITCHERBUTTONSTYLE_H_
#define SWIPESWITCHERBUTTONSTYLE_H_

#include <switcherbuttonstyle.h>
#include <QEasingCurve>

class SwipeSwitcherButtonStyle : public SwitcherButtonStyle
{
    Q_OBJECT
    M_STYLE(SwipeSwitcherButtonStyle)

    M_STYLE_ATTRIBUTE(int, outgoingAnimationDuration, OutgoingAnimationDuration)
    M_STYLE_ATTRIBUTE(QEasingCurve, animationCurve, AnimationCurve)
    M_STYLE_ATTRIBUTE(int, animationCurveOvershoot, AnimationCurveOvershoot)
    M_STYLE_ATTRIBUTE(qreal, scaleAnimationFinalScale, ScaleAnimationFinalScale)
    M_STYLE_ATTRIBUTE(int, incomingAnimationDuration, IncomingAnimationDuration)
    M_STYLE_ATTRIBUTE(QEasingCurve, incomingAnimationCurve, IncomingAnimationCurve)
    M_STYLE_ATTRIBUTE(int, cornerRadius, CornerRadius)
    M_STYLE_ATTRIBUTE(int, editModeAnimationDuration, EditModeAnimationDuration)
    M_STYLE_ATTRIBUTE(QEasingCurve, editModeAnimationCurve, EditModeAnimationCurve)
    M_STYLE_ATTRIBUTE(qreal, brightness, Brightness)
    M_STYLE_ATTRIBUTE(qreal, editModeBrightness, EditModeBrightness)
    M_STYLE_ATTRIBUTE(int, hideDelay, HideDelay)
    M_STYLE_ATTRIBUTE(int, shadowRadius, ShadowRadius)
    M_STYLE_ATTRIBUTE(qreal, shadowStrength, ShadowStrength)
};

class SwipeSwitcherButtonStyleContainer : public SwitcherButtonStyleContainer
{
    M_STYLE_CONTAINER(SwipeSwitcherButtonStyle)
};

#endif /* SWIPESWITCHERBUTTONSTYLE_H_ */
