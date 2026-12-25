#ifndef SWIPELAUNCHERBUTTONMODEL_H_
#define SWIPELAUNCHERBUTTONMODEL_H_

#include <launcherbuttonmodel.h>

class SwipeLauncherButtonModel : public LauncherButtonModel
{
    Q_OBJECT
    M_MODEL(SwipeLauncherButtonModel)

public:
    // guess: enumerator names, after the modes of SwipeLauncherButtonStyle
    enum EditModeState {
        EditModeDisabled,
        EditModeEnabled,
        EditModeReorder,
        EditModeBeingDragged,
        EditModeDroppedToFolder
    };
    enum VisualModeState {
        Normal,
        Background,
        OpenFolder,
        ActiveFolder
    };

private:
    M_MODEL_PROPERTY(SwipeLauncherButtonModel::EditModeState, editMode, EditMode, true, EditModeDisabled)
    M_MODEL_PROPERTY(SwipeLauncherButtonModel::VisualModeState, visualMode, VisualMode, true, Normal)
    M_MODEL_PROPERTY(bool, removable, Removable, true, false)
};

#endif /* SWIPELAUNCHERBUTTONMODEL_H_ */
