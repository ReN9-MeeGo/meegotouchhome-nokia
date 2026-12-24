#ifndef SWIPECLOSEBUTTONSTYLE_H_
#define SWIPECLOSEBUTTONSTYLE_H_

#include <extendedbuttonstyle.h>
#include <QEasingCurve>

class SwipeCloseButtonStyle : public ExtendedButtonStyle
{
    Q_OBJECT
    M_STYLE(SwipeCloseButtonStyle)

    M_STYLE_ATTRIBUTE(int, transitionInDuration, TransitionInDuration)
    M_STYLE_ATTRIBUTE(int, transitionOutDuration, TransitionOutDuration)
    M_STYLE_ATTRIBUTE(QEasingCurve, opacityEasingCurve, OpacityEasingCurve)
    M_STYLE_ATTRIBUTE(QEasingCurve, scaleInEasingCurve, ScaleInEasingCurve)
    M_STYLE_ATTRIBUTE(QEasingCurve, scaleOutEasingCurve, ScaleOutEasingCurve)
};

class SwipeCloseButtonStyleContainer : public ExtendedButtonStyleContainer
{
    M_STYLE_CONTAINER(SwipeCloseButtonStyle)
};

#endif /* SWIPECLOSEBUTTONSTYLE_H_ */
