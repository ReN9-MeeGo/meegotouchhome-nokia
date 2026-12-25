#ifndef SWIPEPANNABLEVIEWPORT_H_
#define SWIPEPANNABLEVIEWPORT_H_

#include <MPannableViewport>
#include <QAbstractAnimation>
#include <QPointF>
#include <QRectF>

class PanningWatcher;
class QPropertyAnimation;

// sizeof 0x2c
class SwipePannableViewport : public MPannableViewport
{
    Q_OBJECT

public:
    SwipePannableViewport(QGraphicsItem *parent = NULL);
    virtual ~SwipePannableViewport();

    //! Shadows MPannableViewport::setWidget() to follow the height of the widget
    void setWidget(QGraphicsWidget *widget);
    void setRangeExtension(qreal extension);
    qreal rangeExtension() const;
    void setRangeAnimationEnabled(bool enabled);
    bool isRangeAnimationEnabled() const;
    QRectF fullRange() const;
    QRectF rangeWithoutExtension() const;
    QAbstractAnimation::State panAnimationState() const;
    void stopPanAnimation();
    PanningWatcher *panningWatcher() const;

signals:
    void userPanStarted();
    void userPanEnded();

public slots:
    void updateRange();
    void startPanAnimationTo(const QPointF &target);

protected:
    virtual void panGestureEvent(QGestureEvent *event, QPanGesture *gesture);

private:
    QPropertyAnimation *positionAnimation; // 0x1c
    bool rangeAnimationEnabled_;            // 0x20
    qreal rangeExtension_;                  // 0x24
    PanningWatcher *panningWatcher_;        // 0x28
};

#endif /* SWIPEPANNABLEVIEWPORT_H_ */
