#ifndef SWIPESWITCHERMODEL_H_
#define SWIPESWITCHERMODEL_H_

#include <switchermodel.h>

// no Q_OBJECT: the original has no metaobject for this class
class SwipeSwitcherModel : public SwitcherModel
{
    M_MODEL(SwipeSwitcherModel)

    M_MODEL_PROPERTY(bool, editModeEnabled, EditModeEnabled, true, false)
    M_MODEL_PROPERTY(bool, positionIndicatorVisible, PositionIndicatorVisible, true, true)
};

#endif /* SWIPESWITCHERMODEL_H_ */
