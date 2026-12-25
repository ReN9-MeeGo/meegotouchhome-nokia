#include "swipelauncherlayoutanimation.h"
#include <MLayout>
#include <QGraphicsWidget>

SwipeLauncherLayoutAnimation::SwipeLauncherLayoutAnimation(MLayout *layout) :
    MLayoutAnimation(layout),
    delayedMode(false),
    enabled(false),
    nextDelay(0),
    initialDelay(0)
{
}

SwipeLauncherLayoutAnimation::~SwipeLauncherLayoutAnimation()
{
}

void SwipeLauncherLayoutAnimation::setItemGeometry(int index, const QRectF &geometry)
{
    if (index < items.count()) {
        AnimationItem &item = items[index];

        if (enabled && geometry != item.widget->geometry()) {
            QPointF offset = item.widget->pos() + QPointF(item.widget->transform().dx(), item.widget->transform().dy()) - geometry.topLeft();
            item.widget->setTransform(QTransform::fromTranslate(offset.x(), offset.y()));
            item.offset = offset;
            item.animated = true;
            item.elapsedTime = 0;

            if (delayedMode) {
                item.delay = nextDelay;
                nextDelay += style()->startAnimationDelay();
            } else {
                item.delay = 0;
            }

            if (state() != Running) {
                start();
            }
        }

        if (item.widget != NULL) {
            item.widget->setGeometry(geometry);
            if (!item.visible) {
                showItemNow(item.widget);
                item.visible = true;
            }
        }
    }
}

void SwipeLauncherLayoutAnimation::itemAddedToLayout(int index)
{
    QGraphicsWidget *widget = dynamic_cast<QGraphicsWidget *>(layout()->itemAt(index));
    if (widget != NULL) {
        items.insert(index, AnimationItem(widget));
        widget->setTransform(QTransform());
    }
}

void SwipeLauncherLayoutAnimation::itemRemovedFromLayout(int index)
{
    if (index >= 0 && index < items.count()) {
        items.removeAt(index);
    }
}

void SwipeLauncherLayoutAnimation::hideItem(int index)
{
    if (index < items.count()) {
        hideItemNow(items[index].widget);
        items[index].visible = false;
    }
}

void SwipeLauncherLayoutAnimation::updateCurrentTime(int currentTime)
{
    int elapsedTime = currentTime - previousTime;
    previousTime = currentTime;

    bool finished = true;
    for (int i = 0; i < items.count(); i++) {
        AnimationItem &item = items[i];
        if (item.animated) {
            item.elapsedTime += elapsedTime;
            qreal time = qMax(0, item.elapsedTime - item.delay);
            qreal duration = style()->duration();
            if (time >= duration) {
                item.widget->setTransform(QTransform());
                item.animated = false;
                item.delay = 0;
            } else {
                qreal progress = time / duration;
                progress = style()->easingCurve().valueForProgress(progress);
                item.widget->setTransform(QTransform::fromTranslate(item.offset.x() * (1 - progress), item.offset.y() * (1 - progress)));
                finished = false;
            }
        }
    }

    if (this->currentTime() > style()->duration()) {
        delayedMode = false;
    }

    if (finished) {
        stop();
        enabled = false;
        initialDelay = 0;
    }
}

void SwipeLauncherLayoutAnimation::animatedDeleteItem(int index)
{
    layout()->removeAt(index);
}

void SwipeLauncherLayoutAnimation::updateState(QAbstractAnimation::State newState, QAbstractAnimation::State)
{
    if (newState == Running) {
        previousTime = currentTime();
    }
}

void SwipeLauncherLayoutAnimation::setInitialDelay(int delay)
{
    initialDelay = delay;
}

void SwipeLauncherLayoutAnimation::setDelayedMode()
{
    delayedMode = true;
    nextDelay = initialDelay;
}

int SwipeLauncherLayoutAnimation::duration() const
{
    return -1;
}

void SwipeLauncherLayoutAnimation::disable()
{
    enabled = false;
    delayedMode = false;
    initialDelay = 0;
}

void SwipeLauncherLayoutAnimation::enable()
{
    enabled = true;
}
