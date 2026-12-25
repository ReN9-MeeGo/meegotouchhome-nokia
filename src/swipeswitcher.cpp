#include <QGestureEvent>
#include <QTapAndHoldGesture>
#include "swipeswitcher.h"
#include "swipeswitcherbutton.h"
#include "homewindowmonitor.h"
#include "mainwindow.h"
#include "windowinfo.h"
#include <MWidgetCreator>

M_REGISTER_WIDGET(SwipeSwitcher)

// Values of the GConf key
static const QString DETAIL_VIEW = "detail_view";
static const QString OVERVIEW = "overview";

void SwipeSwitcher::windowOnTopOfOwnWindow(WindowInfo windowInfo)
{
    QSet<Atom> ignoredTypes = QSet<Atom>() << WindowInfo::NotificationAtom;
    if (windowInfo.types().toSet().intersect(ignoredTypes).isEmpty()) {
        disableEditMode();
    }
}

void SwipeSwitcher::tapAndHoldGestureEvent(QGestureEvent *event, QTapAndHoldGesture *gesture)
{
    if (gesture->state() == Qt::GestureFinished && !model()->editModeEnabled() && !model()->buttons().isEmpty()) {
        QSet<Atom> ignoredTypes = QSet<Atom>() << WindowInfo::NotificationAtom;
        if (!HomeWindowMonitor::instance()->isHomeWindowOnTop(ignoredTypes)) {
            return;
        }

        emit enterEditModeRequested();
        connect(HomeWindowMonitor::instance(), SIGNAL(anyWindowOnTopOfOwnWindow(WindowInfo)),
                this, SLOT(windowOnTopOfOwnWindow(WindowInfo)), Qt::UniqueConnection);
        model()->setEditModeEnabled(true);
    }
    event->accept(gesture);
}

QSharedPointer<SwitcherButton> SwipeSwitcher::createSwitcherButton()
{
    QSharedPointer<SwipeSwitcherButton> button(new SwipeSwitcherButton);
    button->setEditModeEnabled(model()->editModeEnabled());
    connect(this, SIGNAL(switcherVisible()), button.data(), SLOT(showButton()));
    return button;
}

SwipeSwitcher::SwipeSwitcher(MWidget *parent, SwipeSwitcherModel *model) :
    Switcher(parent, model),
    switcherMode("/desktop/meego/switcher/mode"),
    visible(false)
{
    grabGesture(Qt::TapAndHoldGesture);
    grabGesture(Qt::PanGesture);

    connect(HomeWindowMonitor::instance(), SIGNAL(windowStackingOrderChanged(QList<WindowInfo>)),
            this, SLOT(emitSwitcherVisibilitySignal(QList<WindowInfo>)));

    model->setSwitcherMode(switcherMode.value().toString() == OVERVIEW ? SwitcherModel::Overview : SwitcherModel::Detailview);
}

void SwipeSwitcher::emitSwitcherVisibilitySignal(QList<WindowInfo> windowList)
{
    if (!windowList.isEmpty()) {
        bool nowVisible = windowList.last().window() == MainWindow::instance()->winId() || isOnlyCoveredByNotification(windowList);
        if (visible != nowVisible) {
            visible = nowVisible;
            if (visible) {
                emit switcherVisible();
            } else {
                emit switcherHidden();
            }
        }
    }
}

bool SwipeSwitcher::isOnlyCoveredByNotification(QList<WindowInfo> &windowList)
{
    if (windowList.count() > 1) {
        WindowInfo topmost = windowList.last();
        Window windowBelow = windowList.at(windowList.count() - 2).window();
        return topmost.types().contains(WindowInfo::NotificationAtom) && windowBelow == MainWindow::instance()->winId();
    }
    return false;
}

SwipeSwitcher::~SwipeSwitcher()
{
}

void SwipeSwitcher::setVisible(bool visible)
{
    Switcher::setVisible(visible);
    if (!visible && model()->editModeEnabled()) {
        disableEditMode();
    }
}

void SwipeSwitcher::disableEditMode()
{
    disconnect(HomeWindowMonitor::instance(), SIGNAL(anyWindowOnTopOfOwnWindow(WindowInfo)),
               this, SLOT(windowOnTopOfOwnWindow(WindowInfo)));
    model()->setEditModeEnabled(false);
    emit exitEditModeRequested();
}

void SwipeSwitcher::setPositionIndicatorVisible(bool visible)
{
    model()->setPositionIndicatorVisible(visible);
}

void SwipeSwitcher::resetPosition()
{
    emit resetPositionRequested();
}

void SwipeSwitcher::retranslateUi()
{
    emit retranslateUiRequested();
}

void SwipeSwitcher::updateData(const QList<const char *> &modifications)
{
    MWidgetController::updateData(modifications);
    foreach (const char *member, modifications) {
        if (member == SwitcherModel::SwitcherMode) {
            switcherMode.set(model()->switcherMode() == SwitcherModel::Detailview ? DETAIL_VIEW : OVERVIEW);
        }
    }
}

bool SwipeSwitcher::isSwitcherVisible() const
{
    return visible;
}
