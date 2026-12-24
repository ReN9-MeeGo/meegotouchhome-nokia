#ifndef SWIPEEVENTFEEDAREASTYLE_H_
#define SWIPEEVENTFEEDAREASTYLE_H_

#include <MWidgetStyle>

class SwipeEventFeedAreaStyle : public MWidgetStyle
{
    Q_OBJECT
    M_STYLE(SwipeEventFeedAreaStyle)

    M_STYLE_ATTRIBUTE(int, autoUpdateDefaultInterval, AutoUpdateDefaultInterval)
};

class SwipeEventFeedAreaStyleContainer : public MWidgetStyleContainer
{
    M_STYLE_CONTAINER(SwipeEventFeedAreaStyle)
};

#endif /* SWIPEEVENTFEEDAREASTYLE_H_ */
