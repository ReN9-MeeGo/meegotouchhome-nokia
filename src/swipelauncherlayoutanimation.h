#ifndef SWIPELAUNCHERLAYOUTANIMATION_H_
#define SWIPELAUNCHERLAYOUTANIMATION_H_

#include <MLayoutAnimation>
#include <QList>
#include <QPointF>
#include "swipelauncherlayoutanimationstyle.h"

class QGraphicsWidget;

// sizeof 0x24
class SwipeLauncherLayoutAnimation : public MLayoutAnimation
{
    Q_OBJECT
    M_ANIMATION(SwipeLauncherLayoutAnimationStyle)

public:
    SwipeLauncherLayoutAnimation(MLayout *layout);
    virtual ~SwipeLauncherLayoutAnimation();
    virtual void setInitialDelay(int delay);
    virtual int duration() const;
    virtual void itemRemovedFromLayout(int index);
    virtual void itemAddedToLayout(int index);
    virtual void animatedDeleteItem(int index);
    virtual void setItemGeometry(int index, const QRectF &geometry);
    virtual void hideItem(int index);

public slots:
    void setDelayedMode();
    void enable();
    void disable();

protected:
    virtual void updateCurrentTime(int currentTime);
    virtual void updateState(QAbstractAnimation::State newState, QAbstractAnimation::State oldState);

private:
    struct AnimationItem
    {
        AnimationItem(QGraphicsWidget *widget) :
            widget(widget), offset(0, 0), elapsedTime(0), animated(false), visible(false), delay(0) {}

        QGraphicsWidget *widget; // +0x0
        QPointF offset;          // +0x4
        int elapsedTime;         // +0xc
        bool animated;           // +0x10
        bool visible;            // +0x11
        int delay;               // +0x14
    };

    QList<AnimationItem> items; // 0x10
    int previousTime;           // 0x14
    bool delayedMode;           // 0x18
    bool enabled;               // 0x19
    int nextDelay;              // 0x1c
    int initialDelay;           // 0x20
};

#endif /* SWIPELAUNCHERLAYOUTANIMATION_H_ */
