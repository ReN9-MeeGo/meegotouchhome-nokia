#ifndef SWIPESWITCHER_H_
#define SWIPESWITCHER_H_

#include <MGConfItem>
#include <switcher.h>
#include "swipepage.h"
#include "swipeswitchermodel.h"

// sizeof 0x7c
class SwipeSwitcher : public Switcher, public SwipePage
{
    Q_OBJECT
    M_CONTROLLER(SwipeSwitcher)

public:
    SwipeSwitcher(MWidget *parent = NULL, SwipeSwitcherModel *model = new SwipeSwitcherModel);
    virtual ~SwipeSwitcher();
    virtual void setVisible(bool visible);
    virtual void setPositionIndicatorVisible(bool visible);
    virtual void resetPosition();

    // True while the home window is on top or covered only by a notification
    bool isSwitcherVisible() const;

signals:
    void enterEditModeRequested();
    void exitEditModeRequested();
    void resetPositionRequested();
    void retranslateUiRequested();
    void switcherVisible();
    void switcherHidden();

public slots:
    void disableEditMode();
    void windowOnTopOfOwnWindow(WindowInfo windowInfo);
    void emitSwitcherVisibilitySignal(QList<WindowInfo>);

protected:
    virtual void retranslateUi();
    virtual void tapAndHoldGestureEvent(QGestureEvent *event, QTapAndHoldGesture *gesture);
    virtual void updateData(const QList<const char *> &modifications);
    virtual QSharedPointer<SwitcherButton> createSwitcherButton();

private:
    bool isOnlyCoveredByNotification(QList<WindowInfo> &windowList);

    MGConfItem switcherMode; // 0x6c
    bool visible;            // 0x78
};

#endif /* SWIPESWITCHER_H_ */
