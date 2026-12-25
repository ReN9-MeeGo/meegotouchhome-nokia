#include "pathtransformlayoutanimation.h"
#include <QGraphicsWidget>
#include <QPainterPath>

PathTransformAnimation::PathTransformAnimation(QGraphicsWidget *widget) :
    TransformAnimation(widget),
    linearPath(true)
{
}

PathTransformAnimation::~PathTransformAnimation()
{
}

QVariant PathTransformAnimation::interpolated(const QVariant &from, const QVariant &to, qreal progress) const
{
    progress = qBound(qreal(0), progress, qreal(1));

    QPointF start = from.toRectF().center();
    QPointF end = to.toRectF().center();

    QPainterPath path(start);
    if (linearPath) {
        path.lineTo(end);
    } else {
        QPointF control = controlPoint;
        path.quadTo(control + (control - start + control - end) * 0.3333, end);
    }

    QVariant value = TransformAnimation::interpolated(from, to, progress);
    if (from != to) {
        QRectF rect = value.toRectF();
        rect.moveCenter(path.pointAtPercent(progress));
        value.setValue(rect);
    }
    return value;
}

void PathTransformAnimation::setControlPoint(const QPointF &point)
{
    controlPoint = point;
    linearPath = false;
}

void PathTransformAnimation::clearControlPoint()
{
    linearPath = true;
}

void PathTransformAnimation::setStartDelay(qreal delay)
{
    startDelay = delay;
}

qreal PathTransformAnimation::getStartDelay() const
{
    return startDelay;
}

PathTransformLayoutAnimation::PathTransformLayoutAnimation(MLayout *layout) :
    TransformLayoutAnimation(layout),
    freeRunning(false),
    easingCurve(QEasingCurve::OutQuint),
    itemDuration(0)
{
}

PathTransformLayoutAnimation::~PathTransformLayoutAnimation()
{
}

void PathTransformLayoutAnimation::updateCurrentTime(int currentTime)
{
    if (freeRunning) {
        bool running = false;
        foreach (TransformAnimation *animation, animations) {
            if (animation->state() == QAbstractAnimation::Paused) {
                if (currentTime > static_cast<PathTransformAnimation *>(animation)->getStartDelay()) {
                    animation->resume();
                }
            }
            if (animation->state() != QAbstractAnimation::Stopped) {
                running = true;
            }
        }
        if (!running) {
            emit willFinish();
        }
    } else {
        TransformLayoutAnimation::updateCurrentTime(currentTime);
        emit progressUpdated(progress());
    }
}

void PathTransformLayoutAnimation::setItemGeometry(int index, const QRectF &geometry)
{
    TransformAnimation *animation = animations[index];
    if (animation) {
        QGraphicsWidget *item = animation->widget();
        if (item) {
            if (!item->isVisible()) {
                showItemNow(item);
            }

            if (state() != QAbstractAnimation::Running) {
                item->setTransform(QTransform());
                item->setGeometry(geometry);
                animation->setStartValue(geometry);
                animation->setEndValue(geometry);
            } else if (geometry != item->geometry()) {
                animation->setStartValue(animation->currentValue());
                animation->setCurrentTime(0);
                animation->setEndValue(geometry);
                item->setGeometry(geometry);
            }
        }
    }
}

void PathTransformLayoutAnimation::setControlPoint(const QPointF &point)
{
    foreach (TransformAnimation *animation, animations) {
        static_cast<PathTransformAnimation *>(animation)->setControlPoint(point);
    }
}

void PathTransformLayoutAnimation::clearControlPoint()
{
    foreach (TransformAnimation *animation, animations) {
        static_cast<PathTransformAnimation *>(animation)->clearControlPoint();
    }
}

void PathTransformLayoutAnimation::setFreeRunning(bool enabled)
{
    freeRunning = enabled;
    foreach (TransformAnimation *animation, animations) {
        animation->setEasingCurve(enabled ? easingCurve : style()->easingCurve());
        animation->setDuration(enabled ? itemDuration : 1000000);
    }
}

TransformAnimation *PathTransformLayoutAnimation::createAnimation(QGraphicsWidget *widget)
{
    return new PathTransformAnimation(widget);
}

void PathTransformLayoutAnimation::updateState(QAbstractAnimation::State newState, QAbstractAnimation::State oldState)
{
    if (freeRunning) {
        if (newState == QAbstractAnimation::Running) {
            for (int i = 0; i < animations.count(); i++) {
                TransformAnimation *animation = animations[i];
                animation->start();
                animation->pause();
            }
            resetAnimationAttributes();
        }
    } else {
        TransformLayoutAnimation::updateState(newState, oldState);
    }
}

void PathTransformLayoutAnimation::setItemStartDelay(int index, qreal delay)
{
    if (index >= 0 && index < animations.count()) {
        static_cast<PathTransformAnimation *>(animations[index])->setStartDelay(delay);
    }
}

void PathTransformLayoutAnimation::setItemDuration(qreal duration)
{
    itemDuration = duration;
}
