#include "swipeclosebuttonview.h"
#include "swipeclosebutton.h"
#include <QParallelAnimationGroup>
#include <QPropertyAnimation>
#include <MViewCreator>

SwipeCloseButtonView::SwipeCloseButtonView(SwipeCloseButton *controller) :
    MButtonView(controller),
    scaleAnimation(new QPropertyAnimation(controller, "scale", this)),
    opacityAnimation(new QPropertyAnimation(controller, "opacity", this)),
    animationGroup(new QParallelAnimationGroup(this)),
    controller(controller)
{
    connect(animationGroup, SIGNAL(finished()), this, SLOT(finishTransition()));
    animationGroup->addAnimation(opacityAnimation);
    animationGroup->addAnimation(scaleAnimation);

    controller->setScale(controller->isVisible() ? 1.0 : 0.0);
    controller->setOpacity(controller->isVisible() ? 1.0 : 0.0);
}

SwipeCloseButtonView::~SwipeCloseButtonView()
{
}

void SwipeCloseButtonView::applyStyle()
{
    MButtonView::applyStyle();
    opacityAnimation->setEasingCurve(style()->opacityEasingCurve());
}

void SwipeCloseButtonView::setGeometry(const QRectF &rect)
{
    controller->setTransformOriginPoint(QPointF(rect.width() / 2, rect.height() / 2));
    MButtonView::setGeometry(rect);
}

void SwipeCloseButtonView::setActive(bool active)
{
    if (animationGroup->state() == QAbstractAnimation::Running) {
        animationGroup->stop();
    }

    int duration = active ? style()->transitionInDuration() : style()->transitionOutDuration();
    scaleAnimation->setDuration(duration);
    opacityAnimation->setDuration(duration);
    scaleAnimation->setEasingCurve(active ? style()->scaleInEasingCurve() : style()->scaleOutEasingCurve());

    scaleAnimation->setStartValue(controller->scale());
    scaleAnimation->setEndValue(active ? 1 : 0);
    opacityAnimation->setStartValue(controller->opacity());
    opacityAnimation->setEndValue(active ? 1 : 0);
    animationGroup->start();

    if (active) {
        show();
    }
    MWidgetView::setActive(active);
}

void SwipeCloseButtonView::finishTransition()
{
    if (!controller->isActive()) {
        controller->setVisible(false);
    }
}

void SwipeCloseButtonView::drawContents(QPainter *painter, const QStyleOptionGraphicsItem *option) const
{
    painter->setRenderHint(QPainter::SmoothPixmapTransform);
    MButtonView::drawContents(painter, option);
}

M_REGISTER_VIEW_NEW(SwipeCloseButtonView, SwipeCloseButton)
