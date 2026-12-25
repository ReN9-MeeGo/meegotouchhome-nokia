#ifndef SWIPESWITCHERBUTTON_H_
#define SWIPESWITCHERBUTTON_H_

#include <switcherbutton.h>
#include "swipeswitcherbuttonmodel.h"

// sizeof 0x3c
class SwipeSwitcherButton : public SwitcherButton
{
    Q_OBJECT
    M_CONTROLLER(SwipeSwitcherButton)

public:
    SwipeSwitcherButton(QGraphicsItem *parent = NULL, SwipeSwitcherButtonModel *model = new SwipeSwitcherButtonModel);
    virtual ~SwipeSwitcherButton();
    void setEditModeEnabled(bool enabled);
    void setBrightness(qreal brightness);
    void setShadowEnabled(bool enabled);

signals:
    void buttonAboutToBeRemoved(const SwipeSwitcherButton *);
    void buttonHidden();
    void buttonClosed();

public slots:
    void buttonClick();
    void switchToWindow();
    static void setAcceptButtonPress();
    virtual void resetState();
    void onDisplayChangeEvent();
    void hideButton();
    void showButton();
    void closeButton(bool windowAlreadyClosed = false, int windowCloseDelay = 0);
    bool isButtonVisible();

protected:
    virtual void updateData(const QList<const char *> &modifications);
};

#endif /* SWIPESWITCHERBUTTON_H_ */
