#ifndef SWIPELAUNCHERBUTTONMODEL_H_
#define SWIPELAUNCHERBUTTONMODEL_H_

#include <launcherbuttonmodel.h>

class SwipeLauncherButtonModel : public LauncherButtonModel
{
    Q_OBJECT
    M_MODEL(SwipeLauncherButtonModel)

public:
    // guess: enumerator names
    enum EditModeState {
        EditModeDisabled,
        EditModeEnabled
    };
    enum VisualModeState {
        Normal,
        VisualMode1
    };

private:
    M_MODEL_PROPERTY(SwipeLauncherButtonModel::EditModeState, editMode, EditMode, true, EditModeDisabled)
    M_MODEL_PROPERTY(SwipeLauncherButtonModel::VisualModeState, visualMode, VisualMode, true, Normal)
    M_MODEL_PROPERTY(bool, removable, Removable, true, false)
};

#endif /* SWIPELAUNCHERBUTTONMODEL_H_ */
