#ifndef SWIPESWITCHERBUTTONMODEL_H_
#define SWIPESWITCHERBUTTONMODEL_H_

#include <switcherbuttonmodel.h>

class SwipeSwitcherButtonModel : public SwitcherButtonModel
{
    Q_OBJECT
    M_MODEL(SwipeSwitcherButtonModel)

public:
    // guess: enumerator names
    enum State {
        Normal,
        Hidden,
        Closed
    };

private:
    M_MODEL_PROPERTY(bool, editModeEnabled, EditModeEnabled, true, false)
    M_MODEL_PROPERTY(qreal, brightness, Brightness, true, 1.0)
    M_MODEL_PROPERTY(SwipeSwitcherButtonModel::State, buttonState, ButtonState, true, Normal)
    M_MODEL_PROPERTY(bool, windowClosed, WindowClosed, true, false)
    M_MODEL_PROPERTY(int, windowCloseDelay, WindowCloseDelay, true, 0)
    M_MODEL_PROPERTY(bool, shadowEnabled, ShadowEnabled, true, false)
};

#endif /* SWIPESWITCHERBUTTONMODEL_H_ */
