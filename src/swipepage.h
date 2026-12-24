#ifndef SWIPEPAGE_H_
#define SWIPEPAGE_H_

#include <QtGlobal>

// Interface of the pages of the desktop. No virtual destructor in the vtables.
class SwipePage
{

public:
    virtual void setVisible(bool visible) = 0;
    virtual void setPositionIndicatorVisible(bool visible) = 0;
    virtual void resetPosition() = 0;
};

#endif /* SWIPEPAGE_H_ */
