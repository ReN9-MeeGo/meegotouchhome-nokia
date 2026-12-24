#ifndef SWIPECLOSEBUTTONVIEW_H_
#define SWIPECLOSEBUTTONVIEW_H_

#include <MButtonView>
#include "swipeclosebuttonstyle.h"

class QParallelAnimationGroup;
class QPropertyAnimation;
class SwipeCloseButton;

// sizeof 0x1c
class SwipeCloseButtonView : public MButtonView
{
    Q_OBJECT
    M_VIEW(MButtonModel, SwipeCloseButtonStyle)

public:
    SwipeCloseButtonView(SwipeCloseButton *controller);
    virtual ~SwipeCloseButtonView();
    virtual void setActive(bool active);
    virtual void setGeometry(const QRectF &rect);

private slots:
    void finishTransition();

protected:
    virtual void drawContents(QPainter *painter, const QStyleOptionGraphicsItem *option) const;
    virtual void applyStyle();

private:
    QPropertyAnimation *scaleAnimation;      // 0xc
    QPropertyAnimation *opacityAnimation;    // 0x10
    QParallelAnimationGroup *animationGroup; // 0x14
    SwipeCloseButton *controller;            // 0x18
};

#endif /* SWIPECLOSEBUTTONVIEW_H_ */
