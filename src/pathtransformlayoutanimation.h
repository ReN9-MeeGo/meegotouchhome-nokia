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

protected:
    virtual QVariant interpolated(const QVariant &from, const QVariant &to, qreal progress) const;

private:
    QPointF controlPoint; // 0x14
    bool enabled;         // 0x1c
    qreal startAngle;     // 0x20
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

signals:
    void progressUpdated(qreal progress);

protected:
    virtual void updateCurrentTime(int currentTime);
    virtual void updateState(QAbstractAnimation::State newState, QAbstractAnimation::State oldState);
    virtual TransformAnimation *createAnimation(QGraphicsWidget *widget);

private:
    bool pathEnabled;         // 0x40
    QEasingCurve easingCurve; // 0x44
    int focusIndex;           // 0x48
};

#endif /* PATHTRANSFORMLAYOUTANIMATION_H_ */
