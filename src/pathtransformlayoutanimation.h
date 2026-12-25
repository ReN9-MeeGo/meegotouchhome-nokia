#ifndef PATHTRANSFORMLAYOUTANIMATION_H_
#define PATHTRANSFORMLAYOUTANIMATION_H_

#include <QEasingCurve>
#include <QPointF>
#include <transformlayoutanimation.h>

// Declared here because nothing else uses it.
// sizeof 0x24
class PathTransformAnimation : public TransformAnimation
{

public:
    PathTransformAnimation(QGraphicsWidget *widget);
    virtual ~PathTransformAnimation();

    // The item moves along a curve bent towards the control point, without one along a line
    void setControlPoint(const QPointF &point);
    void clearControlPoint();
    void setStartDelay(qreal delay);
    qreal getStartDelay() const;

protected:
    virtual QVariant interpolated(const QVariant &from, const QVariant &to, qreal progress) const;

private:
    QPointF controlPoint; // 0x14
    bool linearPath;      // 0x1c
    qreal startDelay;     // 0x20
};

// sizeof 0x4c
class PathTransformLayoutAnimation : public TransformLayoutAnimation
{
    Q_OBJECT
    M_ANIMATION(TransformLayoutAnimationStyle)

public:
    PathTransformLayoutAnimation(MLayout *layout);
    virtual ~PathTransformLayoutAnimation();
    virtual void setItemGeometry(int index, const QRectF &geometry);

    void setControlPoint(const QPointF &point);
    void clearControlPoint();

    // Free running: every item starts after its own delay and runs for the item duration
    void setFreeRunning(bool enabled);
    void setItemStartDelay(int index, qreal delay);
    void setItemDuration(qreal duration);

signals:
    void progressUpdated(qreal progress);

protected:
    virtual void updateCurrentTime(int currentTime);
    virtual void updateState(QAbstractAnimation::State newState, QAbstractAnimation::State oldState);
    virtual TransformAnimation *createAnimation(QGraphicsWidget *widget);

private:
    bool freeRunning;         // 0x40
    QEasingCurve easingCurve; // 0x44
    int itemDuration;         // 0x48
};

#endif /* PATHTRANSFORMLAYOUTANIMATION_H_ */
