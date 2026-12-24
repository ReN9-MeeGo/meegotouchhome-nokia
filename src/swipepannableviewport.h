#ifndef SWIPEPANNABLEVIEWPORT_H_
#define SWIPEPANNABLEVIEWPORT_H_

#include <MPannableViewport>
#include <QPointF>

class PanningWatcher;
class QPropertyAnimation;

// sizeof 0x2c
class SwipePannableViewport : public MPannableViewport
{
    Q_OBJECT

public:
    SwipePannableViewport(QGraphicsItem *parent = NULL);
    virtual ~SwipePannableViewport();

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
    bool rangeAnimationEnabled;            // 0x20
    qreal rangeExtension;                  // 0x24
    PanningWatcher *panningWatcher;        // 0x28
};

#endif /* SWIPEPANNABLEVIEWPORT_H_ */
