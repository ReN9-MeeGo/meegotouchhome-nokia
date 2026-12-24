#include "swipeclosebutton.h"

SwipeCloseButton::SwipeCloseButton(QGraphicsItem *parent) :
    MButton(parent)
{
    setFlag(QGraphicsItem::ItemIgnoresParentOpacity, true);
    setVisible(false);
    setActive(false);
}

SwipeCloseButton::~SwipeCloseButton()
{
}

void SwipeCloseButton::deactivate()
{
    setActive(false);
}
