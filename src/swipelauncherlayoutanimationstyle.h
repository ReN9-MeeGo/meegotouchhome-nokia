#ifndef SWIPELAUNCHERLAYOUTANIMATIONSTYLE_H_
#define SWIPELAUNCHERLAYOUTANIMATIONSTYLE_H_

#include <MLayoutAnimationStyle>
#include <QEasingCurve>

class SwipeLauncherLayoutAnimationStyle : public MLayoutAnimationStyle
{
    Q_OBJECT
    M_STYLE(SwipeLauncherLayoutAnimationStyle)

    M_STYLE_ATTRIBUTE(int, duration, Duration)
    M_STYLE_ATTRIBUTE(QEasingCurve, easingCurve, EasingCurve)
    M_STYLE_ATTRIBUTE(int, startAnimationDelay, StartAnimationDelay)
};

class SwipeLauncherLayoutAnimationStyleContainer : public MLayoutAnimationStyleContainer
{
    M_STYLE_CONTAINER(SwipeLauncherLayoutAnimationStyle)
};

#endif /* SWIPELAUNCHERLAYOUTANIMATIONSTYLE_H_ */
