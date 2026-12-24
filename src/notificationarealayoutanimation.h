#ifndef NOTIFICATIONAREALAYOUTANIMATION_H_
#define NOTIFICATIONAREALAYOUTANIMATION_H_

#include <MBasicLayoutAnimation>
#include <QList>

class MAbstractWidgetAnimation;
class MLayout;
class MWidgetController;

// sizeof 0x14
class NotificationAreaLayoutAnimation : public MBasicLayoutAnimation
{

public:
    NotificationAreaLayoutAnimation(MLayout *layout, MWidgetController *controller);
    virtual ~NotificationAreaLayoutAnimation();
    virtual void itemRemovedFromLayout(int index);
    virtual void itemAddedToLayout(int index);
    virtual void setItemGeometry(int index, const QRectF &geometry);
    virtual void hideItem(int index);

private:
    QList<MAbstractWidgetAnimation *> animations; // 0x10
};

#endif /* NOTIFICATIONAREALAYOUTANIMATION_H_ */
