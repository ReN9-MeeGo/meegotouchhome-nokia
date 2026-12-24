#ifndef SWIPEDESKTOPSTYLE_H_
#define SWIPEDESKTOPSTYLE_H_

#include <desktopstyle.h>

class SwipeDesktopStyle : public DesktopStyle
{
    Q_OBJECT
    M_STYLE(SwipeDesktopStyle)

    M_STYLE_ATTRIBUTE(bool, quickLaunchBar, QuickLaunchBar)
};

class SwipeDesktopStyleContainer : public DesktopStyleContainer
{
    M_STYLE_CONTAINER(SwipeDesktopStyle)
};

#endif /* SWIPEDESKTOPSTYLE_H_ */
