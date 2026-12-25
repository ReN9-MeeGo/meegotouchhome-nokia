#include <QGestureEvent>
#include <QPanGesture>
#include <QPinchGesture>
#include <QTapGesture>
#include <QApplication>
#include <QGraphicsLinearLayout>
#include <QGraphicsScene>
#include <QPropertyAnimation>
#include <MAction>
#include <MFlowLayoutPolicy>
#include <MLabel>
#include <MLayout>
#include <MNavigationBar>
#include <MPositionIndicator>
#include <MSceneManager>
#include <MToolBar>
#include <MViewCreator>
#include "swipeswitcherview.h"
#include "swipeswitcher.h"
#include "swipeswitcherbutton.h"
#include "swipepannableviewport.h"
#include "itemtransformanchor.h"
#include "pathtransformlayoutanimation.h"
#include "panningwatcher.h"
#include "mainwindow.h"

M_REGISTER_VIEW_NEW(SwipeSwitcherView, SwipeSwitcher)

void SwipeSwitcherView::updateData(const QList<const char *> &modifications)
{
    SwitcherViewBase::updateData(modifications);

    const char *member;
    foreach (member, modifications) {
        if (member == SwitcherModel::Buttons) {
            updateLayout();
            updateEmptyState();
            if (model()->buttons().isEmpty()) {
                emit lastButtonClosed();
            }
        } else if (member == SwitcherModel::TopmostWindow) {
            if (style()->topmostWindowUpdateDelay() == 0 || !static_cast<SwipeSwitcher *>(controller)->isSwitcherVisible()
                || model()->editModeEnabled()) {
                updateTopmostWindow();
            } else {
                topmostWindowTimer.start(style()->topmostWindowUpdateDelay());
            }
        } else if (member == SwipeSwitcherModel::EditModeEnabled) {
            setEditMode(model()->editModeEnabled());
        } else if (member == SwipeSwitcherModel::PositionIndicatorVisible) {
            viewport->positionIndicator()->setEnabled(model()->positionIndicatorVisible());
        }
    }
}

void SwipeSwitcherView::endTransition()
{
    qreal pannedWidgetY = pannedWidget->pos().y();

    attachPannedWidget();
    SwitcherViewBase::endTransition();
    pathLayoutAnimation->setFreeRunning(false);

    if (!layoutAnimation->isCanceled()) {
        viewport->setPosition(QPointF(0, -pannedWidgetY));
        viewport->layout()->activate();
    } else {
        viewport->layout()->activate();
        pannableViewport->setPosition(QPointF(0, pannedPosition));
    }

    if (layoutUpdatePending) {
        updateLayout();
    }
}

void SwipeSwitcherView::endBounce()
{
    SwitcherViewBase::endBounce();
    attachPannedWidget();
    viewport->layout()->activate();

    if (layoutUpdatePending) {
        updateLayout();
    }
}

void SwipeSwitcherView::updateLayout()
{
    if (layoutAnimation->isAnimating() || bounceAnimation->state() != QAbstractAnimation::Stopped) {
        layoutUpdatePending = true;
        return;
    }

    foreach (const QSharedPointer<SwitcherButton> &button, model()->buttons()) {
        if (!buttons.contains(button)) {
            insertButton(0, button);
        }
    }

    foreach (const QSharedPointer<SwitcherButton> &button, buttons) {
        if (!model()->buttons().contains(button)) {
            SwipeSwitcherButton *switcherButton = static_cast<SwipeSwitcherButton *>(button.data());
            if (switcherButton->isButtonVisible()) {
                animatingButtonCloseSet.insert(button);
                connect(switcherButton, SIGNAL(buttonClosed()),
                        this, SLOT(removeButtonFromAnimatingButtonCloseSet()), Qt::UniqueConnection);
                switcherButton->closeButton(true, 0);
            }
            prepareButtonToBeRemoved(switcherButton);
        }
    }

    updateButtonOrder();
    updateButtonStyleNames();
    layoutUpdatePending = false;
}

void SwipeSwitcherView::updateTopmostWindow()
{
    if (!model()->editModeEnabled()) {
        resetViewportPosition();
    }
    updateButtonOrder();
}

void SwipeSwitcherView::updateButtonOrder()
{
    if (layoutAnimation->isAnimating() || bounceAnimation->state() != QAbstractAnimation::Stopped) {
        layoutUpdatePending = true;
        return;
    }

    int topmostIndex = -1;
    for (int i = 0; i < buttons.count(); i++) {
        QSharedPointer<SwitcherButton> button = buttons.at(i);
        if (button->xWindow() == model()->topmostWindow()) {
            topmostIndex = i;
            break;
        }
    }

    if (!static_cast<SwipeSwitcher *>(controller)->isSwitcherVisible()) {
        for (int i = 0; i < buttons.count(); i++) {
            SwipeSwitcherButton *button = static_cast<SwipeSwitcherButton *>(buttons.at(i).data());
            if (i == topmostIndex) {
                button->hideButton();
            } else {
                button->showButton();
            }
        }
    }

    if (topmostIndex > 0) {
        moveButton(0, buttons.at(topmostIndex));
    }
}

void SwipeSwitcherView::prepareButtonToBeRemoved(const SwipeSwitcherButton *button)
{
    foreach (const QSharedPointer<SwitcherButton> &switcherButton, buttons) {
        if (switcherButton.data() == button) {
            removeButton(switcherButton);
            break;
        }
    }
}

void SwipeSwitcherView::removeButton(const QSharedPointer<SwitcherButton> &button)
{
    int index = buttons.indexOf(button);
    if (index != -1 && !pathLayoutAnimation->isAnimating()) {
        int firstMoving = index + 1;
        for (int i = 0; i < buttons.count(); i++) {
            int layoutIndex = pannedLayout->indexOf(buttons[i].data());
            qreal delay = 0;
            if (i >= firstMoving) {
                delay = style()->relayoutTransitionBaseDelay() + style()->relayoutTransitionDelayIncrement() * (i - firstMoving);
            }
            pathLayoutAnimation->setItemStartDelay(layoutIndex, delay);
        }
        pathLayoutAnimation->clearControlPoint();
        pathLayoutAnimation->setItemDuration(style()->buttonTransitionDuration());
        pathLayoutAnimation->setFreeRunning(true);
        pathLayoutAnimation->start();
    }

    pannedLayout->removeItem(button.data());
    button->setParentLayoutItem(controller);
    buttons.removeOne(button);
}

void SwipeSwitcherView::insertButton(int index, const QSharedPointer<SwitcherButton> &button)
{
    connect(button.data(), SIGNAL(buttonAboutToBeRemoved(const SwipeSwitcherButton *)),
            this, SLOT(prepareButtonToBeRemoved(const SwipeSwitcherButton *)), Qt::UniqueConnection);
    static_cast<SwipeSwitcherButton *>(button.data())->setEditModeEnabled(model()->editModeEnabled());
    buttons.insert(index, button);
    overviewPolicy->insertItem(index, button.data());
}

void SwipeSwitcherView::setEditMode(bool enabled)
{
    foreach (QSharedPointer<SwitcherButton> button, model()->buttons()) {
        dynamic_cast<SwipeSwitcherButton *>(button.data())->setEditModeEnabled(enabled);
    }

    if (enabled) {
        style()->editModeEnterFeedback().play();
        navigationBarAnchor->anchor();
        MainWindow::instance()->sceneManager()->appearSceneWindow(editModeNavigationBar);
        controller->grabGesture(Qt::TapGesture);
        viewport->setClipping(false);
        viewport->setMaximumHeight(viewport->geometry().height() - editModeNavigationBar->geometry().height());
        pannableViewport->setRangeAnimationEnabled(true);
    } else {
        navigationBarAnchor->release();
        MainWindow::instance()->sceneManager()->disappearSceneWindow(editModeNavigationBar);
        viewport->setMaximumHeight(-1);
        viewport->setClipping(true);
        controller->ungrabGesture(Qt::TapGesture);
    }

    model()->setPositionIndicatorVisible(false);
}

void SwipeSwitcherView::moveButton(int index, const QSharedPointer<SwitcherButton> &button)
{
    int currentIndex = buttons.indexOf(button);
    if (currentIndex >= 0) {
        overviewPolicy->removeAt(currentIndex);
        overviewPolicy->insertItem(index, button.data());
        buttons.move(currentIndex, index);
    }
}

void SwipeSwitcherView::applySwitcherMode()
{
    if (model()->switcherMode() == SwitcherModel::Detailview) {
        overviewPolicy->setStyleName("SwitcherDetailviewPolicy");
    } else {
        overviewPolicy->setStyleName("SwitcherOverviewPolicy");
    }

    SwitcherViewBase::applySwitcherMode();
    updateButtonStyleNames();
    updateButtonZValues();

    if (layoutAnimation->isAnimating()) {
        pannedLayout->activate();
        positionPannedWidget();

        if (style()->curvedTransition()) {
            QPointF controlPoint = controller->rect().center();
            qreal target = -pannedWidget->pos().y();
            controlPoint += QPointF(0, pannedPosition + (target - pannedPosition) * 0.5);
            pathLayoutAnimation->setControlPoint(controlPoint);
        }
    }
}

void SwipeSwitcherView::updateButtonZValues()
{
    if (overviewPolicy->count() == 0) {
        return;
    }

    if (pinchedButtonPosition < 0) {
        foreach (const QSharedPointer<SwitcherButton> &button, model()->buttons()) {
            button->setZValue(0);
        }
    } else {
        // The pinched button is on top and the others are below it in the order of their distance
        int pinchedIndex = overviewPolicy->indexOf(model()->buttons().at(pinchedButtonPosition).data());
        int count = overviewPolicy->count();
        for (int i = 0; i < count; i++) {
            static_cast<SwitcherButton *>(overviewPolicy->itemAt(i))->setZValue(1.0f + -qAbs(i - pinchedIndex) / (qreal)count);
        }
    }
}

SwipeSwitcherView::SwipeSwitcherView(Switcher *switcher) :
    SwitcherViewBase(switcher),
    editModeNavigationBar(NULL),
    layoutUpdatePending(false),
    emptyStateLabel(new MLabel(switcher)),
    emptyStateAnimation(new QPropertyAnimation(emptyStateLabel, "opacity", this)),
    horizontallyPanning(false)
{
    overviewPolicy = new MFlowLayoutPolicy(pannedLayout);
    overviewPolicy->setObjectName("SwitcherOverviewPolicy");
    pannedLayout->setPolicy(overviewPolicy);

    editModeNavigationBar = createEditModeNavigationBar();

    pannedWidget->setObjectName("SwipeSwitcherPannedWidget");
    pannableViewport = new SwipePannableViewport;
    pannableViewport->setWidget(pannedWidget);
    pannableViewport->setRangeAnimationEnabled(false);
    viewport = pannableViewport;
    viewport->setObjectName("SwipePage");
    viewport->setPanDirection(Qt::Vertical);
    viewport->setVerticalPanningPolicy(MPannableWidget::PanningAlwaysOff);
    viewport->positionIndicator()->setStyleName("CommonPositionIndicatorInverted");
    connect(switcher, SIGNAL(resetPositionRequested()), this, SLOT(resetViewportPosition()));
    mainLayout->addItem(viewport);

    connect(qApp, SIGNAL(panningStateChanged(bool)), this, SLOT(updateHorizontalPanningState(bool)));
    connect(pannableViewport->panningWatcher(), SIGNAL(panningStateChanged(bool)), this, SLOT(updateAnimationStatus()));
    connect(pannableViewport->panningWatcher(), SIGNAL(panningStateChanged(bool)), this, SLOT(updateIndicatorVisibility(bool)));

    pathLayoutAnimation = new PathTransformLayoutAnimation(pannedLayout);
    layoutAnimation = pathLayoutAnimation;
    layoutAnimation->setObjectName("SwitcherLayoutAnimation");
    connect(layoutAnimation, SIGNAL(willFinish()), this, SLOT(endTransition()));
    connect(layoutAnimation, SIGNAL(stateChanged(QAbstractAnimation::State,QAbstractAnimation::State)), this, SLOT(updateAnimationStatus()));
    connect(layoutAnimation, SIGNAL(stateChanged(QAbstractAnimation::State,QAbstractAnimation::State)), this, SLOT(updateButtonShadows()));
    connect(layoutAnimation, SIGNAL(progressUpdated(qreal)), this, SLOT(setTransitionButtonBrightness(qreal)));

    connect(this, SIGNAL(lastButtonClosed()), switcher, SLOT(disableEditMode()));
    connect(switcher, SIGNAL(retranslateUiRequested()), this, SLOT(retranslateView()));
    connect(switcher, SIGNAL(switcherHidden()), this, SLOT(enableSwitcherButtonPresses()));

    closeTimeLine.setCurveShape(QTimeLine::LinearCurve);
    closeTimeLine.setStartFrame(0);
    connect(&closeTimeLine, SIGNAL(frameChanged(int)), this, SLOT(closeButtonsFromEndOfLayoutUntil(int)));

    emptyStateLabel->setStyleName("SwipeSwitcherEmptyState");
    emptyStateLabel->setWordWrap(true);
    //% "No open applications"
    emptyStateLabel->setText(qtTrId("qtn_home_recents_empty"));

    connect(&topmostWindowTimer, SIGNAL(timeout()), this, SLOT(updateTopmostWindow()));
    topmostWindowTimer.setSingleShot(true);

    navigationBarAnchor = new ItemTransformAnchor(editModeNavigationBar, controller->parentItem()->toGraphicsObject(), this);
}

SwipeSwitcherView::~SwipeSwitcherView()
{
    delete editModeNavigationBar;
}

void SwipeSwitcherView::removeButtonFromAnimatingButtonCloseSet()
{
    SwitcherButton *button = dynamic_cast<SwitcherButton *>(sender());
    if (button != NULL) {
        foreach (const QSharedPointer<SwitcherButton> &closingButton, animatingButtonCloseSet) {
            if (closingButton.data() == button) {
                animatingButtonCloseSet.remove(closingButton);
                break;
            }
        }
        enableSwitcherButtonPresses();
    }
}

void SwipeSwitcherView::updateButtonStyleNames()
{
    if (model()->buttons().count() > 0) {
        for (int i = 0; i < model()->buttons().count(); i++) {
            QSharedPointer<SwitcherButton> button = model()->buttons().at(i);
            button->setStyleName(model()->switcherMode() == SwitcherModel::Detailview ? "SwipeDetailviewButton" : "SwipeOverviewButton");
        }
    }
}

void SwipeSwitcherView::closeButtonsFromEndOfLayoutUntil(int untilLayoutIndex)
{
    if (untilLayoutIndex >= 0 && untilLayoutIndex < buttons.count()) {
        for (int i = closingLayoutIndex - 1; i >= untilLayoutIndex; i--) {
            QSharedPointer<SwitcherButton> button = buttons.at(i);
            static_cast<SwipeSwitcherButton *>(button.data())->closeButton(false, closeTimeLine.duration() - closeTimeLine.currentTime());
            closingLayoutIndex = i;
        }
    }
}

MNavigationBar *SwipeSwitcherView::createEditModeNavigationBar()
{
    MNavigationBar *navigationBar = new MNavigationBar;
    navigationBar->setArrowIconVisible(false);
    navigationBar->setEscapeButtonVisible(false);
    navigationBar->dockToolBar(createEditModeToolBar(navigationBar));
    navigationBar->setObjectName("SwipeSwitcherEditModeButtonBarWindow");
    navigationBar->setStyleName("MNavigationBarStyleInverted");
    connect(navigationBar, SIGNAL(disappeared()), this, SLOT(disableRangeAnimation()));
    return navigationBar;
}

MToolBar *SwipeSwitcherView::createEditModeToolBar(MNavigationBar *navigationBar)
{
    doneAction = new MAction(navigationBar);
    doneAction->setLocation(MAction::ToolBarLocation);
    closeAllAction = new MAction(navigationBar);
    closeAllAction->setLocation(MAction::ToolBarLocation);
    connect(doneAction, SIGNAL(triggered()), controller, SLOT(disableEditMode()));
    connect(closeAllAction, SIGNAL(triggered()), this, SLOT(closeAllWindows()));
    retranslateActions();

    MToolBar *toolBar = new MToolBar(navigationBar);
    toolBar->setObjectName("SwipeSwitcherEditModeToolbar");
    toolBar->setStyleName("MToolBarStyleInverted");
    toolBar->addAction(doneAction);
    toolBar->addAction(closeAllAction);
    return toolBar;
}

void SwipeSwitcherView::retranslateView()
{
    //% "No open applications"
    emptyStateLabel->setText(qtTrId("qtn_home_recents_empty"));
    retranslateActions();
}

void SwipeSwitcherView::retranslateActions()
{
    if (doneAction != NULL) {
        //% "Done"
        doneAction->setText(qtTrId("qtn_comm_command_done"));
    }
    if (closeAllAction != NULL) {
        //% "Close all"
        closeAllAction->setText(qtTrId("qtn_home_recents_close_all"));
    }
}

void SwipeSwitcherView::updateAnimationStatus()
{
    bool wasAnimating = animating;
    bool animationsRunning = layoutAnimation->isAnimating()
                             || bounceAnimation->state() != QAbstractAnimation::Stopped
                             || pannableViewport->panningWatcher()->isPanning() || horizontallyPanning;
    if (animationsRunning != wasAnimating) {
        animating = animationsRunning;
        emit animationStateChanged(animating);
    }
}

void SwipeSwitcherView::positionPannedWidget()
{
    if (pinchedButtonPosition != -1) {
        // Keep the pinched button under the fingers
        const QSharedPointer<SwitcherButton> &button = model()->buttons().at(pinchedButtonPosition);
        qreal pinchY = pinchCenter.y() - pannedPosition;
        qreal position = qBound(qreal(0), button->geometry().center().y() - pinchY, pannedLayout->preferredSize().height() - viewport->size().height());
        pannedWidget->setPos(0, -position);
    }
}

void SwipeSwitcherView::pinchEnd()
{
    SwitcherViewBase::pinchEnd();
    pinchedButtonPosition = -1;

    if (!layoutAnimation->isAnimating() && bounceAnimation->state() == QAbstractAnimation::Stopped) {
        attachPannedWidget();
    }
    controller->grabGesture(Qt::TapAndHoldGesture);
}

void SwipeSwitcherView::attachPannedWidget()
{
    if (pannableViewport->widget() == NULL) {
        pannedWidget->setPos(0, -pannedPosition);
        pannableViewport->setPosition(QPointF(0, pannedPosition));
        pannableViewport->setWidget(pannedWidget);
    }
}

void SwipeSwitcherView::pinchBegin(const QPointF &centerPoint)
{
    SwitcherViewBase::pinchBegin(centerPoint);

    if (pinchedButtonPosition != -1) {
        pinchCenter = model()->buttons().at(pinchedButtonPosition)->geometry().center();
        detachPannedWidget();
        controller->ungrabGesture(Qt::TapAndHoldGesture);
    }
}

void SwipeSwitcherView::detachPannedWidget()
{
    pannedPosition = viewport->position().y();
    pannableViewport->setWidget(NULL);
}

void SwipeSwitcherView::tapGestureEvent(QGestureEvent *event, QTapGesture *gesture)
{
    Q_UNUSED(event);

    if (model()->editModeEnabled()) {
        if (gesture->state() == Qt::GestureFinished) {
            // A tap outside the buttons leaves the edit mode
            bool buttonTapped = false;
            QList<QGraphicsItem *> items = controller->scene()->items(gesture->position());
            foreach (QGraphicsItem *item, items) {
                while (dynamic_cast<SwitcherButton *>(item) == NULL && item->parentItem() != NULL) {
                    item = item->parentItem();
                }
                if (dynamic_cast<SwitcherButton *>(item) != NULL) {
                    buttonTapped = true;
                    break;
                }
            }
            if (!buttonTapped) {
                static_cast<SwipeSwitcher *>(controller)->disableEditMode();
            }
        }
    }
}

void SwipeSwitcherView::updateIndicatorVisibility(bool visible)
{
    if (visible) {
        model()->setPositionIndicatorVisible(visible);
    }
}

void SwipeSwitcherView::disableRangeAnimation()
{
    pannableViewport->setRangeAnimationEnabled(false);
}

void SwipeSwitcherView::pinchGestureEvent(QGestureEvent *event, QPinchGesture *gesture)
{
    if (!model()->editModeEnabled()) {
        SwitcherViewBase::pinchGestureEvent(event, gesture);
    } else {
        event->accept(gesture);
    }
}

void SwipeSwitcherView::enableSwitcherButtonPresses()
{
    SwipeSwitcherButton::setAcceptButtonPress();
}

void SwipeSwitcherView::closeAllWindows()
{
    style()->closeAllFeedback().play();

    int count = buttons.count();
    if (count == 0) {
        return;
    }

    if (count == 1) {
        static_cast<SwipeSwitcherButton *>(buttons.at(0).data())->closeButton(false, 0);
    } else {
        closingLayoutIndex = count;
        closeTimeLine.setDuration((buttons.count() - 1) * style()->closeAllDelayIncrement());
        closeTimeLine.setStartFrame(buttons.count() - 1);
        closeTimeLine.setEndFrame(0);
        closeTimeLine.setUpdateInterval(style()->closeAllDelayIncrement());
        emit lastButtonClosed();
        closeTimeLine.start();
    }
}

void SwipeSwitcherView::updateEmptyState()
{
    bool empty = model()->buttons().isEmpty();
    emptyStateLabel->setVisible(empty);
    if (empty) {
        emptyStateAnimation->setStartValue(0.0f);
        emptyStateAnimation->setEndValue(1.0f);
        emptyStateAnimation->setEasingCurve(style()->emptyStateLabelAnimationCurve());
        emptyStateAnimation->setDuration(style()->emptyStateLabelAnimationDuration());
        emptyStateAnimation->start();
    }
    viewport->setVerticalPanningPolicy(empty ? MPannableWidget::PanningAlwaysOff : MPannableWidget::PanningAlwaysOn);
}

void SwipeSwitcherView::setTransitionButtonBrightness(qreal progress)
{
    Q_UNUSED(progress);

    qreal value = layoutAnimation->currentCurveValue();
    qreal middleBrightness = style()->buttonTransitionMiddleBrightness();
    qreal brightness = middleBrightness + 2 * qAbs(value - 0.5f) * (1.0f - middleBrightness);
    for (int i = 0; i < model()->buttons().count(); i++) {
        SwipeSwitcherButton *button = static_cast<SwipeSwitcherButton *>(model()->buttons().at(i).data());
        button->setBrightness(button->zValue() >= 1.0f ? 1.0f : brightness);
    }
}

void SwipeSwitcherView::panGestureEvent(QGestureEvent *event, QPanGesture *gesture)
{
    if (layoutAnimation->isAnimating() || bounceAnimation->state() != QAbstractAnimation::Stopped) {
        event->accept(gesture);
    } else {
        MWidgetView::panGestureEvent(event, gesture);
    }
}

void SwipeSwitcherView::updateButtonShadows()
{
    if (layoutAnimation->isAnimating() && pinchedButtonPosition >= 0) {
        // Only the buttons around the pinched one need a shadow
        int pinchedIndex = overviewPolicy->indexOf(model()->buttons().at(pinchedButtonPosition).data());
        int last = qMin(qMax(pinchedIndex - 4, 0) + 9, overviewPolicy->count());
        int first = qMax(last - 9, 0);
        for (int i = first; i < last; i++) {
            static_cast<SwipeSwitcherButton *>(overviewPolicy->itemAt(i))->setShadowEnabled(true);
        }
    } else {
        for (int i = 0; i < model()->buttons().count(); i++) {
            static_cast<SwipeSwitcherButton *>(model()->buttons().at(i).data())->setShadowEnabled(false);
        }
    }
}

void SwipeSwitcherView::updateHorizontalPanningState(bool isPanning)
{
    horizontallyPanning = isPanning;
    updateAnimationStatus();
}

void SwipeSwitcherView::resetViewportPosition()
{
    viewport->setPosition(QPointF(0, 0));
}
