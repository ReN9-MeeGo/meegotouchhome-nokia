#ifndef EVENTFEEDITEMANIMATIONSTYLE_H_
#define EVENTFEEDITEMANIMATIONSTYLE_H_

#include "widgetscaleanimationstyle.h"

class EventFeedItemAnimationStyle : public WidgetScaleAnimationStyle
{
    Q_OBJECT
    M_STYLE(EventFeedItemAnimationStyle)

    M_STYLE_ATTRIBUTE(qreal, opacity, Opacity)
};

class EventFeedItemAnimationStyleContainer : public WidgetScaleAnimationStyleContainer
{
    M_STYLE_CONTAINER(EventFeedItemAnimationStyle)
};

#endif /* EVENTFEEDITEMANIMATIONSTYLE_H_ */
