#ifndef SWIPEEVENTSSTYLE_H_
#define SWIPEEVENTSSTYLE_H_

#include <MWidgetStyle>

class SwipeEventsStyle : public MWidgetStyle
{
    Q_OBJECT
    M_STYLE(SwipeEventsStyle)

};

class SwipeEventsStyleContainer : public MWidgetStyleContainer
{
    M_STYLE_CONTAINER(SwipeEventsStyle)
};

#endif /* SWIPEEVENTSSTYLE_H_ */
