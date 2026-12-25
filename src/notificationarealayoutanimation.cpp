#include "notificationarealayoutanimation.h"
#include "widgetscaleanimation.h"
#include <MLayout>
#include <MWidgetController>

NotificationAreaLayoutAnimation::NotificationAreaLayoutAnimation(MLayout *layout, MWidgetController *controller) :
    MBasicLayoutAnimation(layout)
{
    MAnimation::style().setParent(controller);
}

NotificationAreaLayoutAnimation::~NotificationAreaLayoutAnimation()
{
}

void NotificationAreaLayoutAnimation::itemAddedToLayout(int index)
{
    animations.insert(index, NULL);
    MBasicLayoutAnimation::itemAddedToLayout(index);
}

void NotificationAreaLayoutAnimation::hideItem(int index)
{
    MAbstractWidgetAnimation *animation = animations[index];
    if (animation != NULL) {
        animation->setTransitionDirection(MAbstractWidgetAnimation::Out);
        animation->start();
    }
    MBasicLayoutAnimation::hideItem(index);
}

void NotificationAreaLayoutAnimation::itemRemovedFromLayout(int index)
{
    delete animations.takeAt(index);
    MBasicLayoutAnimation::itemRemovedFromLayout(index);
}

void NotificationAreaLayoutAnimation::setItemGeometry(int index, const QRectF &geometry)
{
    MWidgetController *widget = dynamic_cast<MWidgetController *>(layout()->itemAt(index));
    if (widget != NULL) {
        if (animations[index] == NULL) {
            MAbstractWidgetAnimation *animation = new WidgetScaleAnimation(widget);
            animation->setTargetWidget(widget);
            animations[index] = animation;
            animation->setTransitionDirection(MAbstractWidgetAnimation::In);
            animation->start();
        }
    }
    MBasicLayoutAnimation::setItemGeometry(index, geometry);
}
