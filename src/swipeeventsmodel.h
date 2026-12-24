#ifndef SWIPEEVENTSMODEL_H_
#define SWIPEEVENTSMODEL_H_

#include <MWidgetModel>

class SwipeEventsModel : public MWidgetModel
{
    Q_OBJECT
    M_MODEL(SwipeEventsModel)

    M_MODEL_PROPERTY(bool, positionIndicatorVisible, PositionIndicatorVisible, true, true)
};

#endif /* SWIPEEVENTSMODEL_H_ */
