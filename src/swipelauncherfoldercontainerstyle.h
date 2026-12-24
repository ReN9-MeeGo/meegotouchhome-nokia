#ifndef SWIPELAUNCHERFOLDERCONTAINERSTYLE_H_
#define SWIPELAUNCHERFOLDERCONTAINERSTYLE_H_

#include <MWidgetStyle>
#include <QEasingCurve>

class SwipeLauncherFolderContainerStyle : public MWidgetStyle
{
    Q_OBJECT
    M_STYLE(SwipeLauncherFolderContainerStyle)

    M_STYLE_PTR_ATTRIBUTE(QPixmap *, folderGradientImage, FolderGradientImage)
    M_STYLE_ATTRIBUTE(QSize, folderGradientSize, FolderGradientSize)
    M_STYLE_ATTRIBUTE(QSize, folderArrowHeadSize, FolderArrowHeadSize)
    M_STYLE_ATTRIBUTE(int, folderBorderWidth, FolderBorderWidth)
    M_STYLE_ATTRIBUTE(int, sizeChangeAnimationDuration, SizeChangeAnimationDuration)
    M_STYLE_ATTRIBUTE(QEasingCurve, sizeChangeAnimationCurve, SizeChangeAnimationCurve)
    M_STYLE_ATTRIBUTE(qreal, openAnimationStartOpacity, OpenAnimationStartOpacity)
    M_STYLE_ATTRIBUTE(qreal, closeAnimationTargetOpacity, CloseAnimationTargetOpacity)
    M_STYLE_ATTRIBUTE(QEasingCurve, openAnimationOpacityCurve, OpenAnimationOpacityCurve)
    M_STYLE_ATTRIBUTE(QEasingCurve, closeAnimationOpacityCurve, CloseAnimationOpacityCurve)
};

class SwipeLauncherFolderContainerStyleContainer : public MWidgetStyleContainer
{
    M_STYLE_CONTAINER(SwipeLauncherFolderContainerStyle)
};

#endif /* SWIPELAUNCHERFOLDERCONTAINERSTYLE_H_ */
