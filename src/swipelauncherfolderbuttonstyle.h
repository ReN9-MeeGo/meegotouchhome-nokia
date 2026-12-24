#ifndef SWIPELAUNCHERFOLDERBUTTONSTYLE_H_
#define SWIPELAUNCHERFOLDERBUTTONSTYLE_H_

#include "swipelauncherbuttonstyle.h"

class SwipeLauncherFolderButtonStyle : public SwipeLauncherButtonStyle
{
    Q_OBJECT
    M_STYLE(SwipeLauncherFolderButtonStyle)

    M_STYLE_ATTRIBUTE(QSize, smallIconSize, SmallIconSize)
    M_STYLE_ATTRIBUTE(qreal, smallIconSpacing, SmallIconSpacing)
    M_STYLE_ATTRIBUTE(QString, emptyIconId, EmptyIconId)
};

class SwipeLauncherFolderButtonStyleContainer : public SwipeLauncherButtonStyleContainer
{
    M_STYLE_CONTAINER(SwipeLauncherFolderButtonStyle)
};

#endif /* SWIPELAUNCHERFOLDERBUTTONSTYLE_H_ */
