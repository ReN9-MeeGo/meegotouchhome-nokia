#include "swipepannableviewport.h"
#include "swipepannableviewportstyle.h"
#include <MApplication>
#include <MTheme>
#include <QPropertyAnimation>
#include "panningwatcher.h"

SwipePannableViewport::SwipePannableViewport(QGraphicsItem *parent) :
    MPannableViewport(parent),
    positionAnimation(new QPropertyAnimation(this, "position", this)),
    rangeAnimationEnabled_(true),
    rangeExtension_(0),
    panningWatcher_(new PanningWatcher(*this, this))
{
    setAutoRange(false);
    connect(positionAnimation, SIGNAL(finished()), this, SLOT(updateRange()));
    connect(this, SIGNAL(heightChanged()), this, SLOT(updateRange()));
    connect(panningWatcher_, SIGNAL(panningStateChanged(bool)), qApp, SLOT(applyPanningState(bool)));
}

SwipePannableViewport::~SwipePannableViewport()
{
}

void SwipePannableViewport::setWidget(QGraphicsWidget *widget)
{
    if (this->widget()) {
        disconnect(this->widget(), SIGNAL(heightChanged()), this, SLOT(updateRange()));
    }
    MPannableViewport::setWidget(widget);
    if (widget) {
        connect(widget, SIGNAL(heightChanged()), this, SLOT(updateRange()));
    }
    updateRange();
}

void SwipePannableViewport::panGestureEvent(QGestureEvent *event, QPanGesture *gesture)
{
    if (positionAnimation->state() == QAbstractAnimation::Running) {
        positionAnimation->stop();
        setRange(fullRange());
    }
    MPannableWidget::panGestureEvent(event, gesture);
    if (panningWatcher_->isPanning()) {
        emit userPanStarted();
    }
}

void SwipePannableViewport::setRangeExtension(qreal extension)
{
    rangeExtension_ = extension;
    updateRange();
}

void SwipePannableViewport::updateRange()
{
    if (physics() && widget()) {
        QRectF newRange = fullRange();
        if (position().y() > newRange.height()) {
            if (rangeAnimationEnabled_) {
                // The range is updated when the animation has finished
                startPanAnimationTo(QPointF(position().x(), newRange.height()));
            } else if (positionAnimation->state() != QAbstractAnimation::Running) {
                setPosition(QPointF(position().x(), newRange.height()));
                setRange(newRange);
            }
        } else {
            setRange(newRange);
        }
    }
}

void SwipePannableViewport::startPanAnimationTo(const QPointF &target)
{
    positionAnimation->stop();

    const SwipePannableViewportStyle *style = static_cast<const SwipePannableViewportStyle *>(
        MTheme::style("SwipePannableViewportStyle", objectName()));
    positionAnimation->setDuration(style->returnAnimationDuration());
    positionAnimation->setEasingCurve(style->returnAnimationEasingCurve());
    MTheme::releaseStyle(style);

    positionAnimation->setStartValue(position());
    positionAnimation->setEndValue(target);
    positionAnimation->start();
}

QRectF SwipePannableViewport::rangeWithoutExtension() const
{
    QRectF range = fullRange();
    range.setHeight(range.height() - rangeExtension_);
    return range;
}

QRectF SwipePannableViewport::fullRange() const
{
    qreal height = 0;
    if (widget()) {
        height = qMax(qreal(0), widget()->size().height() - size().height() + rangeExtension_);
    }
    return QRectF(0, 0, 0, height);
}

QAbstractAnimation::State SwipePannableViewport::panAnimationState() const
{
    return positionAnimation->state();
}

void SwipePannableViewport::stopPanAnimation()
{
    positionAnimation->stop();
}

PanningWatcher *SwipePannableViewport::panningWatcher() const
{
    return panningWatcher_;
}

qreal SwipePannableViewport::rangeExtension() const
{
    return rangeExtension_;
}

bool SwipePannableViewport::isRangeAnimationEnabled() const
{
    return rangeAnimationEnabled_;
}

void SwipePannableViewport::setRangeAnimationEnabled(bool enabled)
{
    rangeAnimationEnabled_ = enabled;
}
