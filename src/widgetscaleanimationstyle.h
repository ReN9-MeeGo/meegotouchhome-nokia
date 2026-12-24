#ifndef WIDGETSCALEANIMATIONSTYLE_H_
#define WIDGETSCALEANIMATIONSTYLE_H_

#include <MAbstractWidgetAnimationStyle>
#include <QEasingCurve>

class WidgetScaleAnimationStyle : public MAbstractWidgetAnimationStyle
{
    Q_OBJECT
    M_STYLE(WidgetScaleAnimationStyle)

    // guess: only the setter's name differing from the property is known
    M_STYLE_ATTRIBUTE(QEasingCurve, easingCurve, EasingCurveType)
    M_STYLE_ATTRIBUTE(qreal, scale, Scale)
};

class WidgetScaleAnimationStyleContainer : public MAbstractWidgetAnimationStyleContainer
{
    M_STYLE_CONTAINER(WidgetScaleAnimationStyle)
};

#endif /* WIDGETSCALEANIMATIONSTYLE_H_ */
