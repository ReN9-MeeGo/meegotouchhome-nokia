#ifndef SWIPELAUNCHERSTYLE_H_
#define SWIPELAUNCHERSTYLE_H_

#include <launcherstyle.h>
#include <MFeedback>

class SwipeLauncherStyle : public LauncherStyle
{
    Q_OBJECT
    M_STYLE(SwipeLauncherStyle)

    M_STYLE_ATTRIBUTE(QString, customButtonStyleLanguages, CustomButtonStyleLanguages)
    M_STYLE_ATTRIBUTE(MFeedback, editModeEnterFeedback, EditModeEnterFeedback)
    M_STYLE_ATTRIBUTE(int, editModeDragStartHoldTimeout, EditModeDragStartHoldTimeout)
};

class SwipeLauncherStyleContainer : public LauncherStyleContainer
{
    M_STYLE_CONTAINER(SwipeLauncherStyle)
};

#endif /* SWIPELAUNCHERSTYLE_H_ */
