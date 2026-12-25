#include <MOnDisplayChangeEvent>
#include "swipeswitcherbutton.h"

// Only one button may react to a click at a time
static bool acceptButtonPress = true;

SwipeSwitcherButton::SwipeSwitcherButton(QGraphicsItem *parent, SwipeSwitcherButtonModel *model) :
    SwitcherButton(parent, model)
{
    disconnect(this, SIGNAL(clicked()), this, SLOT(switchToWindow()));
    connect(this, SIGNAL(clicked(bool)), this, SLOT(buttonClick()));
}

SwipeSwitcherButton::~SwipeSwitcherButton()
{
}

void SwipeSwitcherButton::setEditModeEnabled(bool enabled)
{
    model()->setEditModeEnabled(enabled);
}

void SwipeSwitcherButton::updateData(const QList<const char *> &modifications)
{
    foreach (const char *member, modifications) {
        if (member == SwipeSwitcherButtonModel::EditModeEnabled) {
            disconnect(this, SIGNAL(clicked(bool)), this, SLOT(buttonClick()));
            if (!model()->editModeEnabled()) {
                connect(this, SIGNAL(clicked(bool)), this, SLOT(buttonClick()));
            }
        }
    }
}

void SwipeSwitcherButton::buttonClick()
{
    if (!model()->editModeEnabled()) {
        if (acceptButtonPress && model()->buttonState() == SwipeSwitcherButtonModel::Normal) {
            connect(this, SIGNAL(buttonHidden()), this, SLOT(switchToWindow()));
            hideButton();
            acceptButtonPress = false;
        }
    }
}

void SwipeSwitcherButton::switchToWindow()
{
    disconnect(this, SIGNAL(buttonHidden()), this, SLOT(switchToWindow()));
    SwitcherButton::switchToWindow();
}

void SwipeSwitcherButton::resetState()
{
    SwitcherButton::resetState();
    model()->setWindowClosed(false);
    model()->setWindowCloseDelay(0);
    model()->setButtonState(SwipeSwitcherButtonModel::Normal);
}

void SwipeSwitcherButton::onDisplayChangeEvent()
{
    MOnDisplayChangeEvent event(isOnDisplay(), QRectF());
    SwitcherButton::onDisplayChangeEvent(&event);
}

void SwipeSwitcherButton::showButton()
{
    if (model()->buttonState() != SwipeSwitcherButtonModel::Closed) {
        model()->setButtonState(SwipeSwitcherButtonModel::Normal);
        disconnect(this, SIGNAL(buttonHidden()), this, SLOT(switchToWindow()));
        setAcceptButtonPress();
    }
}

void SwipeSwitcherButton::closeButton(bool windowAlreadyClosed, int windowCloseDelay)
{
    if (model()->buttonState() != SwipeSwitcherButtonModel::Closed) {
        model()->setWindowClosed(windowAlreadyClosed);
        model()->setWindowCloseDelay(windowCloseDelay);
        model()->setButtonState(SwipeSwitcherButtonModel::Closed);
        emit buttonAboutToBeRemoved(this);
    }
}

void SwipeSwitcherButton::hideButton()
{
    if (model()->buttonState() != SwipeSwitcherButtonModel::Closed) {
        model()->setButtonState(SwipeSwitcherButtonModel::Hidden);
    }
}

bool SwipeSwitcherButton::isButtonVisible()
{
    return model()->buttonState() == SwipeSwitcherButtonModel::Normal;
}

void SwipeSwitcherButton::setBrightness(qreal brightness)
{
    model()->setBrightness(brightness);
}

void SwipeSwitcherButton::setShadowEnabled(bool enabled)
{
    model()->setShadowEnabled(enabled);
}

void SwipeSwitcherButton::setAcceptButtonPress()
{
    acceptButtonPress = true;
}
