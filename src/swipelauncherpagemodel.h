#ifndef SWIPELAUNCHERPAGEMODEL_H_
#define SWIPELAUNCHERPAGEMODEL_H_

#include <launcherpagemodel.h>
#include <QAbstractAnimation>
#include <QSharedPointer>
#include <MWidgetController>
#include "swipelauncherfolderbutton.h"

class SwipeLauncherPageModel : public LauncherPageModel
{
    Q_OBJECT
    M_MODEL(SwipeLauncherPageModel)

    M_MODEL_PROPERTY(int, placeholderIndex, PlaceholderIndex, true, -1)
    M_MODEL_PROPERTY(QSharedPointer<MWidgetController>, placeholderItem, PlaceholderItem, true, QSharedPointer<MWidgetController>())
    M_MODEL_PROPERTY(bool, editModeEnabled, EditModeEnabled, true, false)
    M_MODEL_PROPERTY(QAbstractAnimation::State, layoutAnimationState, LayoutAnimationState, true, QAbstractAnimation::Stopped)
    M_MODEL_PROPERTY(bool, positionIndicatorVisible, PositionIndicatorVisible, true, false)
    M_MODEL_PROPERTY(QSharedPointer<SwipeLauncherButton>, draggedButton, DraggedButton, true, QSharedPointer<SwipeLauncherButton>())
    M_MODEL_PROPERTY(bool, viewportClippingEnabled, ViewportClippingEnabled, true, false)
    M_MODEL_PROPERTY(QSharedPointer<SwipeLauncherFolderButton>, openFolderButton, OpenFolderButton, true, QSharedPointer<SwipeLauncherFolderButton>())
    M_MODEL_PROPERTY(int, dragToMainPageTimeout, DragToMainPageTimeout, true, 600)
    M_MODEL_PROPERTY(QSharedPointer<SwipeLauncherFolderButton>, buttonIndicatingFoldering, ButtonIndicatingFoldering, true, QSharedPointer<SwipeLauncherFolderButton>())
    M_MODEL_PROPERTY(QSharedPointer<SwipeLauncherButton>, buttonBeingDroppedIntoFolder, ButtonBeingDroppedIntoFolder, true, QSharedPointer<SwipeLauncherButton>())
    M_MODEL_PROPERTY(int, folderButtonOverlapEnterThreshold, FolderButtonOverlapEnterThreshold, true, 0)
    M_MODEL_PROPERTY(int, folderButtonOverlapExitThreshold, FolderButtonOverlapExitThreshold, true, 0)
};

#endif /* SWIPELAUNCHERPAGEMODEL_H_ */
