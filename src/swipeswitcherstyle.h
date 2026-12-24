#ifndef SWIPESWITCHERSTYLE_H_
#define SWIPESWITCHERSTYLE_H_

#include <switcherstyle.h>
#include <MFeedback>
#include <QEasingCurve>

class SwipeSwitcherStyle : public SwitcherStyle
{
    Q_OBJECT
    M_STYLE(SwipeSwitcherStyle)

    M_STYLE_ATTRIBUTE(bool, curvedTransition, CurvedTransition)
    M_STYLE_ATTRIBUTE(int, closeAllDelayIncrement, CloseAllDelayIncrement)
    M_STYLE_ATTRIBUTE(int, emptyStateLabelAnimationDuration, EmptyStateLabelAnimationDuration)
    M_STYLE_ATTRIBUTE(QEasingCurve, emptyStateLabelAnimationCurve, EmptyStateLabelAnimationCurve)
    M_STYLE_ATTRIBUTE(int, relayoutTransitionBaseDelay, RelayoutTransitionBaseDelay)
    M_STYLE_ATTRIBUTE(int, relayoutTransitionDelayIncrement, RelayoutTransitionDelayIncrement)
    M_STYLE_ATTRIBUTE(int, buttonTransitionDuration, ButtonTransitionDuration)
    M_STYLE_ATTRIBUTE(qreal, buttonTransitionMiddleBrightness, ButtonTransitionMiddleBrightness)
    M_STYLE_ATTRIBUTE(int, editModeEnterAnimationDuration, EditModeEnterAnimationDuration)
    M_STYLE_ATTRIBUTE(int, topmostWindowUpdateDelay, TopmostWindowUpdateDelay)
    M_STYLE_ATTRIBUTE(MFeedback, closeAllFeedback, CloseAllFeedback)
    M_STYLE_ATTRIBUTE(MFeedback, editModeEnterFeedback, EditModeEnterFeedback)
};

class SwipeSwitcherStyleContainer : public SwitcherStyleContainer
{
    M_STYLE_CONTAINER(SwipeSwitcherStyle)
};

#endif /* SWIPESWITCHERSTYLE_H_ */
