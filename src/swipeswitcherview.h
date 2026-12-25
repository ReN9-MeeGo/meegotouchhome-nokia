#ifndef SWIPESWITCHERVIEW_H_
#define SWIPESWITCHERVIEW_H_

#include <QHash>
#include <QList>
#include <QPointF>
#include <QSharedPointer>
#include <QTimeLine>
#include <QTimer>
#include <QSet>
#include <switcherviewbase.h>
#include "swipeswitchermodel.h"
#include "swipeswitcherstyle.h"

class ItemTransformAnchor;
class MAction;
class MFlowLayoutPolicy;
class MLabel;
class MNavigationBar;
class MToolBar;
class PathTransformLayoutAnimation;
class QPropertyAnimation;
class SwipePannableViewport;
class SwipeSwitcherButton;
class SwitcherButton;

// sizeof 0xa0
class SwipeSwitcherView : public SwitcherViewBase
{
    Q_OBJECT
    M_VIEW(SwipeSwitcherModel, SwipeSwitcherStyle)

public:
    SwipeSwitcherView(Switcher *controller);
    virtual ~SwipeSwitcherView();

signals:
    void lastButtonClosed();

protected slots:
    virtual void endTransition();
    virtual void endBounce();
    virtual void updateAnimationStatus();

private slots:
    void retranslateView();
    void resetViewportPosition();
    void enableSwitcherButtonPresses();
    void closeAllWindows();
    void updateTopmostWindow();
    void closeButtonsFromEndOfLayoutUntil(int untilLayoutIndex);
    void prepareButtonToBeRemoved(const SwipeSwitcherButton *button);
    void updateLayout();
    void removeButtonFromAnimatingButtonCloseSet();
    void setTransitionButtonBrightness(qreal progress);
    void updateHorizontalPanningState(bool isPanning);
    void updateIndicatorVisibility(bool visible);
    void updateButtonShadows();
    void disableRangeAnimation();

protected:
    virtual void panGestureEvent(QGestureEvent *event, QPanGesture *gesture);
    virtual void pinchGestureEvent(QGestureEvent *event, QPinchGesture *gesture);
    virtual void tapGestureEvent(QGestureEvent *event, QTapGesture *gesture);
    virtual void updateData(const QList<const char *> &modifications);
    virtual void applySwitcherMode();
    virtual void pinchBegin(const QPointF &centerPoint);
    virtual void pinchEnd();

private:
    MNavigationBar *createEditModeNavigationBar();
    MToolBar *createEditModeToolBar(MNavigationBar *navigationBar);
    void retranslateActions();

    void updateEmptyState();
    void updateButtonStyleNames();
    void updateButtonZValues();
    void updateButtonOrder();
    void setEditMode(bool enabled);

    void insertButton(int index, const QSharedPointer<SwitcherButton> &button);
    void moveButton(int index, const QSharedPointer<SwitcherButton> &button);
    void removeButton(const QSharedPointer<SwitcherButton> &button);

    // The panned widget is outside the viewport while the mode changes
    void detachPannedWidget();
    void attachPannedWidget();
    void positionPannedWidget();

    MAction *doneAction;                            // 0x38
    MAction *closeAllAction;                        // 0x3c
    MNavigationBar *editModeNavigationBar;          // 0x40
    MFlowLayoutPolicy *overviewPolicy;              // 0x44
    PathTransformLayoutAnimation *pathLayoutAnimation; // 0x48
    void *unused4c;                                 // 0x4c
    QList<QSharedPointer<SwitcherButton> > buttons; // 0x50
    QSet<QSharedPointer<SwitcherButton> > animatingButtonCloseSet; // 0x54
    bool layoutUpdatePending;                       // 0x58
    QPointF pinchCenter;                            // 0x5c
    qreal pannedPosition;                           // 0x64
    QTimeLine closeTimeLine;                        // 0x68
    int closingLayoutIndex;                         // 0x70
    MLabel *emptyStateLabel;                        // 0x74
    QPropertyAnimation *emptyStateAnimation;        // 0x78
    bool horizontallyPanning;                       // 0x7c
    QTimer topmostWindowTimer;                      // 0x80
    SwipePannableViewport *pannableViewport;        // 0x98
    ItemTransformAnchor *navigationBarAnchor;       // 0x9c
};

#endif /* SWIPESWITCHERVIEW_H_ */
