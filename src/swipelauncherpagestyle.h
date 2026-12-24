#ifndef SWIPELAUNCHERPAGESTYLE_H_
#define SWIPELAUNCHERPAGESTYLE_H_

#include <launcherpagestyle.h>
#include <QEasingCurve>

class SwipeLauncherPageStyle : public LauncherPageStyle
{
    Q_OBJECT
    M_STYLE(SwipeLauncherPageStyle)

    M_STYLE_ATTRIBUTE(qreal, dragPanVelocityFactor, DragPanVelocityFactor)
    M_STYLE_ATTRIBUTE(qreal, dragPanMaximumVelocity, DragPanMaximumVelocity)
    M_STYLE_ATTRIBUTE(qreal, dragPanStartThreshold, DragPanStartThreshold)
    M_STYLE_ATTRIBUTE(int, dragToMainPageTimeout, DragToMainPageTimeout)
    M_STYLE_ATTRIBUTE(qreal, folderContentVerticalOffsetFromButtonTop, FolderContentVerticalOffsetFromButtonTop)
    M_STYLE_ATTRIBUTE(qreal, folderContentMinimumTopMargin, FolderContentMinimumTopMargin)
    M_STYLE_ATTRIBUTE(qreal, folderContentMinimumBottomMargin, FolderContentMinimumBottomMargin)
    M_STYLE_ATTRIBUTE(qreal, folderContentMinimumBottomMarginInEditMode, FolderContentMinimumBottomMarginInEditMode)
    M_STYLE_ATTRIBUTE(int, buttonPositionAnimationDuration, ButtonPositionAnimationDuration)
    M_STYLE_ATTRIBUTE(QEasingCurve, buttonPositionAnimationCurve, ButtonPositionAnimationCurve)
    M_STYLE_ATTRIBUTE(qreal, folderButtonOverlapEnterThreshold, FolderButtonOverlapEnterThreshold)
    M_STYLE_ATTRIBUTE(qreal, folderButtonOverlapExitThreshold, FolderButtonOverlapExitThreshold)
};

class SwipeLauncherPageStyleContainer : public LauncherPageStyleContainer
{
    M_STYLE_CONTAINER(SwipeLauncherPageStyle)
};

#endif /* SWIPELAUNCHERPAGESTYLE_H_ */
