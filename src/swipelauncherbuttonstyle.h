#ifndef SWIPELAUNCHERBUTTONSTYLE_H_
#define SWIPELAUNCHERBUTTONSTYLE_H_

#include <launcherbuttonstyle.h>
#include <MFeedback>
#include <QEasingCurve>

class SwipeLauncherButtonStyle : public LauncherButtonStyle
{
    Q_OBJECT
    M_STYLE(SwipeLauncherButtonStyle)

    M_STYLE_ATTRIBUTE(qreal, opacity, Opacity)
    M_STYLE_ATTRIBUTE(int, opacityDuration, OpacityDuration)
    M_STYLE_ATTRIBUTE(QEasingCurve, opacityEasingCurve, OpacityEasingCurve)
    M_STYLE_ATTRIBUTE(qreal, zoom, Zoom)
    M_STYLE_ATTRIBUTE(int, zoomDuration, ZoomDuration)
    M_STYLE_ATTRIBUTE(QEasingCurve, zoomEasingCurve, ZoomEasingCurve)
    // guess: only the setter's name differing from the property is known
    M_STYLE_ATTRIBUTE(int, zoomOvershoot, ZoomEasingCurveOvershoot)
    M_STYLE_ATTRIBUTE(qreal, closeAnimationZoom, CloseAnimationZoom)
    M_STYLE_ATTRIBUTE(int, closeAnimationDuration, CloseAnimationDuration)
    M_STYLE_ATTRIBUTE(QEasingCurve, closeAnimationEasingCurve, CloseAnimationEasingCurve)
    M_STYLE_ATTRIBUTE(MFeedback, closeFeedback, CloseFeedback)
    M_STYLE_ATTRIBUTE(qreal, dropShadowRadius, DropShadowRadius)
    M_STYLE_ATTRIBUTE(QColor, dropShadowColor, DropShadowColor)
    M_STYLE_ATTRIBUTE(qreal, dropShadowOpacity, DropShadowOpacity)
    M_STYLE_ATTRIBUTE(QPointF, closeButtonPosition, CloseButtonPosition)
    M_STYLE_ATTRIBUTE(MFeedback, styleModeFeedback, StyleModeFeedback)
};

class SwipeLauncherButtonStyleContainer : public LauncherButtonStyleContainer
{
    M_STYLE_CONTAINER(SwipeLauncherButtonStyle)
    M_STYLE_MODE(EditModeEnabled)
    M_STYLE_MODE(EditModeReorder)
    M_STYLE_MODE(EditModeBeingDragged)
    M_STYLE_MODE(EditModeDroppedToFolder)
    M_STYLE_MODE(Background)
    M_STYLE_MODE(BackgroundEditMode)
    M_STYLE_MODE(OpenFolder)
    M_STYLE_MODE(OpenFolderEditMode)
    M_STYLE_MODE(ActiveFolder)

public:
    // guess: protected in MStyleContainer, but the view calls it
    using MStyleContainer::currentMode;
};

#endif /* SWIPELAUNCHERBUTTONSTYLE_H_ */
