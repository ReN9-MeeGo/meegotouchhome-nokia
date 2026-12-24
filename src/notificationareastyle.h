#ifndef NOTIFICATIONAREASTYLE_H_
#define NOTIFICATIONAREASTYLE_H_

#include <MWidgetStyle>

class NotificationAreaStyle : public MWidgetStyle
{
    Q_OBJECT
    M_STYLE(NotificationAreaStyle)

    M_STYLE_ATTRIBUTE(int, clearAllAnimationDuration, ClearAllAnimationDuration)
    M_STYLE_ATTRIBUTE(int, updateLayoutPolicyDelay, UpdateLayoutPolicyDelay)
};

class NotificationAreaStyleContainer : public MWidgetStyleContainer
{
    M_STYLE_CONTAINER(NotificationAreaStyle)
};

#endif /* NOTIFICATIONAREASTYLE_H_ */
