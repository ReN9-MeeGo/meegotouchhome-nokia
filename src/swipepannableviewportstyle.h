#ifndef SWIPEPANNABLEVIEWPORTSTYLE_H_
#define SWIPEPANNABLEVIEWPORTSTYLE_H_

#include <MWidgetStyle>
#include <QEasingCurve>

class SwipePannableViewportStyle : public MWidgetStyle
{
    Q_OBJECT
    M_STYLE(SwipePannableViewportStyle)

    M_STYLE_ATTRIBUTE(int, returnAnimationDuration, ReturnAnimationDuration)
    M_STYLE_ATTRIBUTE(QEasingCurve, returnAnimationEasingCurve, ReturnAnimationEasingCurve)
};

class SwipePannableViewportStyleContainer : public MWidgetStyleContainer
{
    M_STYLE_CONTAINER(SwipePannableViewportStyle)
};

#endif /* SWIPEPANNABLEVIEWPORTSTYLE_H_ */
