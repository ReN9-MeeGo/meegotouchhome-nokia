#include "swipelauncherpageview.h"
#include <MApplication>
#include <MFlowLayoutPolicy>
#include <MLayout>
#include <MPannableViewport>
#include <MPhysics2DPanning>
#include <MPositionIndicator>
#include <MTheme>
#include <MViewCreator>
#include <QGraphicsLinearLayout>
#include <QGraphicsSceneMouseEvent>
#include <QMapIterator>
#include <QPropertyAnimation>
#include <QSet>
#include "swipelauncherbutton.h"
#include "swipelauncherbuttonstyle.h"
#include "swipelauncherfolderbutton.h"
#include "swipelauncherfoldercontainer.h"
#include "swipelauncherlayoutanimation.h"
#include "swipelauncherpage.h"
#include "swipepannableviewport.h"

static const int DRAG_PAN_INTERVAL = 16;

SwipeLauncherPageView::SwipeLauncherPageView(SwipeLauncherPage *controller) :
    MWidgetView(controller),
    lastDragPosition(0, 0),
    currentDragPosition(0, 0),
    pannedWidget(controller->pannedWidget),
    viewport(new SwipePannableViewport(controller)),
    controller(controller),
    layout(new MLayout),
    layoutPolicy(new MFlowLayoutPolicy(layout)),
    positionBeforeFolder(-1),
    positionBeforeInputMethod(-1)
{
    QGraphicsLinearLayout *viewportLayout = new QGraphicsLinearLayout(Qt::Vertical);
    viewportLayout->setContentsMargins(0, 0, 0, 0);
    viewportLayout->setSpacing(0);
    viewportLayout->addItem(viewport);
    controller->setLayout(viewportLayout);

    layoutPolicy->setObjectName("LauncherPageFlowLayoutPolicy");
    pannedWidget->setLayout(layout);
    pannedWidget->setStyleName("SwipeLauncherPannedWidget");

    viewport->setWidget(pannedWidget);
    viewport->setObjectName("SwipePage");
    viewport->setPanDirection(Qt::Vertical);
    viewport->positionIndicator()->setStyleName("CommonPositionIndicatorInverted");

    connect(controller, SIGNAL(resetPositionRequested()), this, SLOT(resetViewportPosition()));
    connect(viewport, SIGNAL(userPanStarted()), this, SLOT(enablePositionIndicator()));
    connect(controller, SIGNAL(focusToButtonRequested(const QString&)), this, SLOT(focusToButton(const QString&)));
    connect(this, SIGNAL(stopPagedPanningRequested()), qApp, SIGNAL(stopPagedPanningRequested()));

    layoutAnimation = new SwipeLauncherLayoutAnimation(layout);

    connect(&dragPanTimer, SIGNAL(timeout()), this, SLOT(dragPan()));
    dragPanTimer.setInterval(DRAG_PAN_INTERVAL);

    connect(controller, SIGNAL(geometryChanged()), this, SLOT(updateViewportHeight()));

    folderContainer = SwipeLauncherPage::folderContainer.data();
    folderContainer->setZValue(1);

    positionAnimation = new QPropertyAnimation(this);
    positionAnimation->setPropertyName("pos");
    connect(positionAnimation, SIGNAL(finished()), controller, SLOT(dropButtonIntoFolder()));

    connect(controller, SIGNAL(openFolderButtonTransformedPositionChanged()), this, SLOT(focusFolderContainerToOpenFolderButton()));
}

SwipeLauncherPageView::~SwipeLauncherPageView()
{
    // The items are owned by shared pointers in the model
    layout->removeItem(model()->placeholderItem().data());
    foreach (QSharedPointer<LauncherButton> button, model()->launcherButtons()) {
        layout->removeItem(button.data());
    }
}

void SwipeLauncherPageView::updateData(const QList<const char *> &modifications)
{
    MWidgetView::updateData(modifications);
    const char *member;
    foreach (member, modifications) {
        if (member == SwipeLauncherPageModel::PlaceholderIndex) {
            layoutAnimation->enable();
            if (model()->placeholderIndex() < 0) {
                layoutAnimation->setDelayedMode();
                layout->invalidate();
                layout->activate();
            } else {
                if (!model()->placeholderItem().isNull() && model()->placeholderItem()->parentLayoutItem() != layout) {
                    layoutAnimation->setDelayedMode();
                }
                layoutPolicy->removeItem(model()->placeholderItem().data());
                layoutPolicy->insertItem(model()->placeholderIndex(), model()->placeholderItem().data());
            }
        } else if (member == LauncherPageModel::LauncherButtons) {
            if (layout->count() > model()->launcherButtons().count() || !model()->openFolderButton().isNull()) {
                layoutAnimation->setDelayedMode();
                layoutAnimation->enable();
            } else {
                layoutAnimation->disable();
            }
            updateLayoutFromModel();
        } else if (member == SwipeLauncherPageModel::PositionIndicatorVisible) {
            viewport->positionIndicator()->setEnabled(model()->positionIndicatorVisible());
        } else if (member == SwipeLauncherPageModel::DraggedButton) {
            if (!model()->draggedButton().isNull()) {
                viewport->ungrabGesture(Qt::PanGesture);
                stopPanning();
                lastDragPosition = QPointF(0, 0);
                currentDragPosition = lastDragPosition;
                dragPanSpeed = 0;
                dragPanTimer.start();
            } else {
                dragPanTimer.stop();
                viewport->grabGesture(Qt::PanGesture);
                model()->setPositionIndicatorVisible(false);
                updateZValues();
            }
        } else if (member == SwipeLauncherPageModel::ViewportClippingEnabled) {
            viewport->setClipping(model()->viewportClippingEnabled());
        } else if (member == SwipeLauncherPageModel::EditModeEnabled) {
            model()->setPositionIndicatorVisible(false);
            folderContainer->setEditMode(model()->editModeEnabled());
        } else if (member == SwipeLauncherPageModel::OpenFolderButton) {
            if (!model()->openFolderButton().isNull()) {
                viewport->setRangeAnimationEnabled(false);
                extendViewportRange();
                positionBeforeFolder = viewport->position().y();
                model()->setPositionIndicatorVisible(false);
                viewport->ungrabGesture(Qt::PanGesture);
                folderContainer->openFolder(model()->openFolderButton()->folderPage(), model()->openFolderButton()->folderName());
                focusFolderContainerToOpenFolderButton(true);
                updateFolderContainerHeight();
                connect(folderContainer, SIGNAL(inputMethodAboutToBeShown()), this, SLOT(prepareForInputMethodToBeShown()), Qt::UniqueConnection);
                connect(folderContainer, SIGNAL(inputMethodAboutToBeHidden()), this, SLOT(prepareForInputMethodToBeHidden()), Qt::UniqueConnection);
                connect(viewport, SIGNAL(rangeChanged(QRectF)), this, SLOT(updateFolderContainerHeight()), Qt::UniqueConnection);
                folderContainer->startOpenAnimation();
            } else {
                folderContainer->closeFolder();
                viewport->grabGesture(Qt::PanGesture);
                if (model()->draggedButton().isNull()) {
                    restorePositionBeforeFolder();
                    removeViewportRangeExtension();
                    viewport->setRangeAnimationEnabled(true);
                } else {
                    viewport->setRangeAnimationEnabled(true);
                    removeViewportRangeExtension();
                }
            }
        } else if (member == SwipeLauncherPageModel::ButtonBeingDroppedIntoFolder) {
            if (!model()->buttonBeingDroppedIntoFolder().isNull() && !model()->buttonIndicatingFoldering().isNull()) {
                layoutAnimation->setInitialDelay(style()->buttonPositionAnimationDuration());
                layout->removeItem(model()->buttonBeingDroppedIntoFolder().data());
                positionAnimation->setTargetObject(model()->buttonBeingDroppedIntoFolder().data());
                positionAnimation->setStartValue(model()->buttonBeingDroppedIntoFolder()->geometry().topLeft());
                positionAnimation->setEndValue(model()->buttonIndicatingFoldering()->geometry().topLeft());
                positionAnimation->start();
            } else {
                positionAnimation->stop();
            }
        }
    }
}

void SwipeLauncherPageView::updateLayoutFromModel()
{
    // Set of buttons in layout
    QSet<LauncherButton *> layoutButtons;
    for (int i = 0; i < layout->count(); i++) {
        LauncherButton *button = dynamic_cast<LauncherButton *>(layout->itemAt(i));
        if (button) {
            layoutButtons.insert(button);
        }
    }

    // List of buttons in model (list needed to assure the order of buttons)
    QList<LauncherButton *> modelButtonsList;
    foreach (QSharedPointer<LauncherButton> modelButton, model()->launcherButtons()) {
        modelButtonsList.append(modelButton.data());
    }

    // Set of buttons in model
    QSet<LauncherButton *> modelButtonsSet(modelButtonsList.toSet());

    // Remove from layout the buttons that don't exist any more in model
    QSet<LauncherButton *> deletedButtons = layoutButtons - modelButtonsSet;
    foreach (LauncherButton *deletedButton, deletedButtons) {
        removeButtonFromLayout(deletedButton);
    }

    // Get buttons that are new in model to a map (with model list index as a key) for sorting
    QSet<LauncherButton *> newButtons = modelButtonsSet - layoutButtons;
    QMap<int, LauncherButton *> newButtonsSorted;
    foreach (LauncherButton *addedButton, newButtons) {
        newButtonsSorted.insert(modelButtonsList.indexOf(addedButton), addedButton);
    }

    // Add new buttons to layout in sorted order
    QMapIterator<int, LauncherButton *> iter(newButtonsSorted);
    while (iter.hasNext()) {
        iter.next();
        layoutPolicy->insertItem(iter.key(), iter.value());
    }

    if (newButtonsSorted.count() == 1) {
        SwipeLauncherFolderButton *folderButton = dynamic_cast<SwipeLauncherFolderButton *>(newButtonsSorted.begin().value());
        if (folderButton) {
            // Show the new folder
            viewport->layout()->activate();
            panTo(positionForButton(folderButton));
        }
    }

    if (!deletedButtons.isEmpty() && folderContainer->folderPage().data() == controller) {
        folderContainer->animatedAdjustContentSize();
    }

    if (model()->draggedButton().isNull()) {
        updateZValues();
    }
}

void SwipeLauncherPageView::focusToButton(const QString &desktopEntryPath)
{
    QSharedPointer<LauncherButton> button = controller->button(desktopEntryPath);
    if (!button.isNull()) {
        panToButton(button.data());
    }
}

void SwipeLauncherPageView::updateZValues()
{
    int index = 1;
    foreach (const QSharedPointer<LauncherButton> &button, model()->launcherButtons()) {
        index++;
        button->setZValue(qreal(1) / index);
    }
}

void SwipeLauncherPageView::updateViewportHeight()
{
    if (!model()->draggedButton().isNull() && controller->isFolderContainerOwner()) {
        qreal heightChange = controller->geometry().height() - viewport->geometry().height();
        int buttonHeight = static_cast<const SwipeLauncherButtonStyle *>(MTheme::style("SwipeLauncherButtonStyle", ""))->maximumSize().height();
        qreal contentHeight = pannedWidget->geometry().height();
        qreal buttonPosition = pannedWidget->mapFromItem(controller, model()->draggedButton()->pos()).y();
        if (viewport->isRangeAnimationEnabled() && heightChange < 0 && contentHeight - buttonHeight <= buttonPosition &&
                contentHeight > viewport->geometry().height()) {
            // Keep the last row visible when the page becomes lower
            panTo(QPointF(0, viewport->range().height() - heightChange));
        }
    }
    viewport->setMaximumHeight(controller->geometry().height());
}

void SwipeLauncherPageView::setupModel()
{
    MWidgetView::setupModel();
    QList<const char *> modifications;
    modifications << LauncherPageModel::LauncherButtons << SwipeLauncherPageModel::ViewportClippingEnabled
                  << SwipeLauncherPageModel::EditModeEnabled << SwipeLauncherPageModel::PositionIndicatorVisible;
    updateData(modifications);
}

void SwipeLauncherPageView::applyStyle()
{
    MWidgetView::applyStyle();
    model()->setDragToMainPageTimeout(style()->dragToMainPageTimeout());
    model()->setFolderButtonOverlapEnterThreshold(style()->folderButtonOverlapEnterThreshold());
    model()->setFolderButtonOverlapExitThreshold(style()->folderButtonOverlapExitThreshold());
    positionAnimation->setEasingCurve(style()->buttonPositionAnimationCurve());
    positionAnimation->setDuration(style()->buttonPositionAnimationDuration());
}

void SwipeLauncherPageView::removeButtonFromLayout(LauncherButton *button)
{
    layout->removeItem(button);
}

void SwipeLauncherPageView::updateFolderContainerHeight()
{
    folderContainer->setMinimumHeight(viewport->range().height() + viewport->size().height());
}

void SwipeLauncherPageView::panToButton(LauncherButton *button)
{
    // The position of the button is needed
    layout->activate();
    viewport->layout()->activate();
    viewport->setPosition(positionForButton(button));
}

QPointF SwipeLauncherPageView::positionForButton(LauncherButton *button)
{
    qreal maximumPosition = viewport->rangeWithoutExtension().height();
    qreal margin = viewport->geometry().height() / 2 - button->geometry().height() / 2;
    qreal position = 0;
    if (button->pos().y() - margin >= maximumPosition) {
        position = maximumPosition;
    } else if (margin > button->pos().y()) {
        position = 0;
    } else {
        position = button->pos().y() - margin;
    }
    return QPointF(0, position);
}

void SwipeLauncherPageView::resetViewportPosition()
{
    viewport->stopPanAnimation();
    viewport->setPosition(QPointF(0, 0));
    viewport->updateRange();
}

void SwipeLauncherPageView::restorePositionBeforeFolder()
{
    if (viewport->position().y() != positionBeforeFolder && positionBeforeFolder >= 0) {
        qreal maximumPosition = viewport->rangeWithoutExtension().height();
        if (positionBeforeFolder > maximumPosition) {
            positionBeforeFolder = maximumPosition;
        }
        panTo(QPointF(0, positionBeforeFolder));
    }
    positionBeforeFolder = -1;
}

void SwipeLauncherPageView::focusFolderContainerToOpenFolderButton(bool animate)
{
    if (!model()->openFolderButton().isNull()) {
        qreal offset = folderPanOffset();
        if (offset != 0) {
            QPointF position(0, viewport->position().y() + offset);
            if (animate) {
                panTo(position);
            } else {
                viewport->stopPanAnimation();
                viewport->setPosition(position);
            }
        }
        updateFolderContentPosition();
    }
}

void SwipeLauncherPageView::prepareForInputMethodToBeHidden()
{
    if (positionBeforeInputMethod >= 0 && positionBeforeInputMethod != viewport->position().y()) {
        panTo(QPointF(viewport->position().x(), positionBeforeInputMethod));
        positionBeforeInputMethod = -1;
    }
}

void SwipeLauncherPageView::prepareForInputMethodToBeShown()
{
    positionBeforeInputMethod = viewport->position().y();
}

void SwipeLauncherPageView::panTo(const QPointF &position)
{
    stopPanning();
    viewport->startPanAnimationTo(position);
}

void SwipeLauncherPageView::stopPanning()
{
    model()->setPositionIndicatorVisible(false);
    viewport->physics()->pointerRelease();
    viewport->physics()->stop();
    viewport->stopPanAnimation();
    emit stopPagedPanningRequested();
}

void SwipeLauncherPageView::mouseMoveEvent(QGraphicsSceneMouseEvent *event)
{
    if (lastDragPosition.isNull()) {
        lastDragPosition = event->pos();
        currentDragPosition = event->lastPos();
    }

    if (!model()->draggedButton().isNull()) {
        qreal viewportPosition = viewport->position().y();
        qreal y = event->pos().y();
        qreal viewportHeight = viewport->rect().height();
        qreal threshold = style()->dragPanStartThreshold();
        qreal distance = 0;
        if (y < threshold && viewportPosition > 0) {
            distance = y - threshold;
        } else if (y > viewportHeight - threshold && viewportPosition < viewport->range().height()) {
            distance = y - (viewportHeight - threshold);
        }

        if (viewport->panAnimationState() != QAbstractAnimation::Running) {
            dragPanSpeed = distance * style()->dragPanVelocityFactor();
        }
        if (dragPanSpeed > 0 && dragPanSpeed > style()->dragPanMaximumVelocity()) {
            dragPanSpeed = style()->dragPanMaximumVelocity();
        } else if (dragPanSpeed < 0 && dragPanSpeed < -style()->dragPanMaximumVelocity()) {
            dragPanSpeed = -style()->dragPanMaximumVelocity();
        }

        lastDragPosition = event->pos();
        event->accept();
    }
}

void SwipeLauncherPageView::mousePressEvent(QGraphicsSceneMouseEvent *event)
{
    lastDragPosition = event->pos();
}

void SwipeLauncherPageView::enablePositionIndicator()
{
    model()->setPositionIndicatorVisible(true);
}

void SwipeLauncherPageView::disablePositionIndicator()
{
    model()->setPositionIndicatorVisible(false);
}

void SwipeLauncherPageView::dragPan()
{
    viewport->setPosition(viewport->position() + QPointF(0, dragPanSpeed));
    if (dragPanSpeed != 0) {
        model()->setPositionIndicatorVisible(true);
    }
    moveDraggedButton(lastDragPosition - currentDragPosition);
    currentDragPosition = lastDragPosition;
}

void SwipeLauncherPageView::moveDraggedButton(const QPointF &offset)
{
    if (!model()->draggedButton().isNull()) {
        model()->draggedButton()->moveBy(offset.x(), offset.y());
        controller->updateDrag();
    }
}

QSizeF SwipeLauncherPageView::sizeHint(Qt::SizeHint which, const QSizeF &constraint) const
{
    if (which == Qt::PreferredSize) {
        return pannedWidget->sizeHint(which);
    }
    return MWidgetView::sizeHint(which, constraint);
}

qreal SwipeLauncherPageView::folderPanOffset()
{
    // The transformation moves the button while the folder opens, it is not part of the final position
    QTransform transform = model()->openFolderButton()->transform();
    QPointF position = model()->openFolderButton()->mapToItem(controller, -transform.dx(), -transform.dy());
    qreal buttonTop = position.y();
    qreal height = controller->size().height();
    qreal contentHeight = folderContainer->contentGeometry().height();
    qreal bottomMargin = model()->editModeEnabled() ? style()->folderContentMinimumBottomMarginInEditMode() : style()->folderContentMinimumBottomMargin();
    qreal contentTop = buttonTop + style()->folderContentVerticalOffsetFromButtonTop();
    qreal maximumTop = height - (contentHeight + bottomMargin);
    if (maximumTop < style()->folderContentMinimumTopMargin()) {
        maximumTop = style()->folderContentMinimumTopMargin();
    }
    qreal offset = 0;
    if (contentTop > maximumTop) {
        offset = contentTop - maximumTop;
    } else if (buttonTop < 0) {
        offset = buttonTop;
    }
    return offset;
}

void SwipeLauncherPageView::updateFolderContentPosition()
{
    if (!model()->openFolderButton().isNull()) {
        QTransform transform = model()->openFolderButton()->transform();
        qreal x = (model()->openFolderButton()->pos() - QPointF(-transform.dx(), -transform.dy())).x();
        qreal y = (model()->openFolderButton()->pos() - QPointF(-transform.dx(), -transform.dy())).y() + style()->folderContentVerticalOffsetFromButtonTop();
        x += model()->openFolderButton()->size().width() / 2;
        folderContainer->setContentPosition(QPointF(x, y));
    }
}

void SwipeLauncherPageView::extendViewportRange()
{
    viewport->setRangeExtension(viewport->size().height());
}

void SwipeLauncherPageView::removeViewportRangeExtension()
{
    viewport->setRangeExtension(0);
}

M_REGISTER_VIEW_NEW(SwipeLauncherPageView, SwipeLauncherPage)
