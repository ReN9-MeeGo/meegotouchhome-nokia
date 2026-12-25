#ifndef SWIPESWITCHERBUTTONVIEW_H_
#define SWIPESWITCHERBUTTONVIEW_H_

#include <QTimer>
#include <switcherbuttonview.h>
#include <switcherbuttonviewxeventlistener.h>
#include "swipeswitcherbuttonmodel.h"
#include "swipeswitcherbuttonstyle.h"

class QParallelAnimationGroup;
class QPropertyAnimation;
class SwipeCloseButton;
class SwipeSwitcherButton;

// sizeof 0x8
class SwipeSwitcherButtonAnimationState : public QObject
{
    Q_OBJECT

public:

signals:
    void animationStateChanged(bool animating);

public slots:
    void setAnimationState(bool animating = false);
};

// sizeof 0x98
class SwipeSwitcherButtonView : public SwitcherButtonView
{
    Q_OBJECT
    M_VIEW(SwipeSwitcherButtonModel, SwipeSwitcherButtonStyle)
    Q_PROPERTY(qreal brightness READ brightness WRITE setBrightness)

public:
    SwipeSwitcherButtonView(SwipeSwitcherButton *controller);
    virtual ~SwipeSwitcherButtonView();
    qreal brightness() const;
    void setBrightness(qreal brightness);
    virtual bool event(QEvent *event);
    virtual QPainterPath shape() const;

signals:
    void buttonHidden();
    void buttonClosed();

private slots:
    void runShowAnimation();
    void runHideAnimation();
    void runAnimation();
    void informStateAnimated();

protected:
    virtual void drawBackground(QPainter *painter, const QStyleOptionGraphicsItem *option) const;
    virtual void updateData(const QList<const char *> &modifications);
    virtual void setupModel();
    virtual void applyStyle();

private:
    friend class SwipeSwitcherButtonViewXEventListener;

    void createCloseButton();
    void setEditMode(bool enabled);
    bool queryWindowHasStatusBar() const;
    bool windowPropertyChanged(Window window, Atom property);

    SwipeCloseButton *closeButton;           // 0x64
    QParallelAnimationGroup *animationGroup; // 0x68
    QPropertyAnimation *opacityAnimation;    // 0x6c
    QPropertyAnimation *scaleAnimation;      // 0x70
    QPropertyAnimation *brightnessAnimation; // 0x74
    QTimer animationTimer;                   // 0x78
    qreal currentBrightness;                 // 0x90
    bool windowHasStatusBar;                 // 0x94
};

#endif /* SWIPESWITCHERBUTTONVIEW_H_ */
