#include "swipeevents.h"
#include <MWidgetCreator>
M_REGISTER_WIDGET(SwipeEvents)

SwipeEvents::SwipeEvents(QGraphicsItem *parent) :
    MWidgetController(new SwipeEventsModel, parent)
{
}

SwipeEvents::~SwipeEvents()
{
}

void SwipeEvents::setVisible(bool visible)
{
    MWidgetController::setVisible(visible);
}

void SwipeEvents::setPositionIndicatorVisible(bool visible)
{
    model()->setPositionIndicatorVisible(visible);
}

void SwipeEvents::resetPosition()
{
    emit resetPositionRequested();
}
