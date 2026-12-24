#ifndef SWIPELAUNCHERMODEL_H_
#define SWIPELAUNCHERMODEL_H_

#include <launchermodel.h>

class SwipeLauncherModel : public LauncherModel
{
    Q_OBJECT
    M_MODEL(SwipeLauncherModel)

    M_MODEL_PROPERTY(bool, editModeEnabled, EditModeEnabled, true, false)
};

#endif /* SWIPELAUNCHERMODEL_H_ */
