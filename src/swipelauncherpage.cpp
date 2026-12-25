#include "swipelauncherpage.h"
#include "swipelauncherbutton.h"
#include "swipelauncherfolderbutton.h"
#include "swipelauncherfoldercontainer.h"
#include "swipelauncherpageview.h"
#include <MCancelEvent>
#include <MDesktopEntry>
#include <MInputMethodState>
#include <MWidgetCreator>
#include <QCoreApplication>
#include <QFileInfo>
#include <QGestureEvent>
#include <QGraphicsScene>
#include <QGraphicsSceneMouseEvent>
#include <QPanGesture>
#include <QTapAndHoldGesture>
#include <QTapGesture>
#include <cfloat>
// These pull in X11, whose macros break the Qt headers above
#include "homewindowmonitor.h"
#include "windowinfo.h"

M_REGISTER_WIDGET(SwipeLauncherPage)

QSharedPointer<SwipeLauncherFolderContainer> SwipeLauncherPage::folderContainer;

SwipeLauncherPage::SwipeLauncherPage(MWidget *parent) :
    LauncherPage(new SwipeLauncherPageModel, parent),
    placeholderPosition(-1),
    pannedWidget(new MWidgetController(this))
{
    grabGesture(Qt::TapAndHoldGesture);
    grabGesture(Qt::PanGesture, Qt::IgnoredGesturesPropagateToParent);

    if (folderContainer.isNull()) {
        folderContainer = QSharedPointer<SwipeLauncherFolderContainer>(new SwipeLauncherFolderContainer);
    }
    connect(folderContainer.data(), SIGNAL(tapAndHoldGestureFinished(bool)), this, SIGNAL(tapAndHoldGestureFinished(bool)));

    dragToMainPageTimer.setSingleShot(true);
    connect(&dragToMainPageTimer, SIGNAL(timeout()), this, SLOT(dragButtonToMainPage()));
}

SwipeLauncherPage::~SwipeLauncherPage()
{
    // The folder container is shared by all pages
    if (!folderContainer.isNull() && folderContainer->parentItem() == pannedWidget) {
        folderContainer->setParentItem(NULL);
    }
}

bool SwipeLauncherPage::finishDragOf(const QString &desktopEntryPath)
{
    if (isButtonBeingDragged() && QFileInfo(model()->draggedButton()->desktopEntry()).fileName() == QFileInfo(desktopEntryPath).fileName()) {
        return finishDrag();
    }
    return false;
}

void SwipeLauncherPage::mouseReleaseEvent(QGraphicsSceneMouseEvent *event)
{
    LauncherPage::mouseReleaseEvent(event);
    finishDragOnEvent(event);
}

void SwipeLauncherPage::cancelEvent(MCancelEvent *event)
{
    LauncherPage::cancelEvent(event);
    finishDragOnEvent(event);
}

bool SwipeLauncherPage::finishDragOnEvent(QEvent *event)
{
    bool finished = dragToMainPageTimer.isActive() ? dragButtonToMainPage(true) : finishDrag();
    if (finished) {
        event->accept();
    }
    return finished;
}

void SwipeLauncherPage::setEditModeEnabled(bool enabled)
{
    if (enabled) {
        grabGesture(Qt::TapGesture);
    } else {
        finishDrag();
        if (model()->openFolderButton().isNull()) {
            ungrabGesture(Qt::TapGesture);
        }
    }
    model()->setEditModeEnabled(enabled);
    setButtonsEditModeEnabled(enabled);
}

QVariant SwipeLauncherPage::itemChange(GraphicsItemChange change, const QVariant &value)
{
    if (change == ItemVisibleChange && !value.toBool() && isButtonBeingDragged()) {
        finishDrag();
    }
    return LauncherPage::itemChange(change, value);
}

bool SwipeLauncherPage::finishDrag()
{
    if (isButtonBeingDragged()) {
        model()->draggedButton()->setDetached(false);
        if (model()->buttonIndicatingFoldering().isNull() || !model()->draggedButton().objectCast<SwipeLauncherFolderButton>().isNull()) {
            placeButton(model()->draggedButton());
            resetDrag();
        } else {
            startDropIntoFolder();
        }
        return true;
    }
    return false;
}

void SwipeLauncherPage::tapAndHoldGestureEvent(QGestureEvent *event, QTapAndHoldGesture *gesture)
{
    if (gesture->state() == Qt::GestureFinished) {
        startDragButtonAt(gesture->position());
        emit tapAndHoldGestureFinished(isButtonBeingDragged());
    }
    event->accept(gesture);
}

void SwipeLauncherPage::startDragButtonAt(const QPointF &scenePosition)
{
    QSharedPointer<LauncherButton> button = buttonAtScenePosition(scenePosition);
    if (!button.isNull() && isVisible()) {
        QSet<Atom> ignoredWindows = QSet<Atom>() << WindowInfo::NotificationAtom;
        if (HomeWindowMonitor::instance()->isHomeWindowOnTop(ignoredWindows)) {
            startDrag(detachButton(button->desktopEntry()));
        } else {
            MCancelEvent event;
            QCoreApplication::sendEvent(button.data(), &event);
        }
    }
}

void SwipeLauncherPage::startDrag(const QSharedPointer<LauncherButton> &button)
{
    if (!isButtonBeingDragged() && !button.isNull() && !button.staticCast<SwipeLauncherButton>()->isBeingRemoved()) {
        if (!model()->buttonBeingDroppedIntoFolder().isNull()) {
            dropButtonIntoFolder();
        }

        model()->setPlaceholderItem(button);
        model()->setDraggedButton(button.staticCast<SwipeLauncherButton>());
        setButtonsEditMode(SwipeLauncherButtonModel::EditModeReorder);
        model()->draggedButton()->setEditMode(SwipeLauncherButtonModel::EditModeBeingDragged);
        grabMouse();

        foreach (const QSharedPointer<LauncherButton> &launcherButton, model()->launcherButtons()) {
            MCancelEvent event;
            QCoreApplication::sendEvent(launcherButton.data(), &event);
        }

        button->setParentItem(pannedWidget);
        updateDrag();
    }
}

void SwipeLauncherPage::updateDrag()
{
    if (!model()->draggedButton().isNull() && !model()->placeholderItem().isNull()) {
        QPointF scenePosition = model()->draggedButton()->mapToScene(model()->draggedButton()->rect().center());
        QPointF position = pannedWidget->mapFromScene(scenePosition);

        if (folderContainer->isVisible() && !folderContainer->contentGeometry().contains(folderContainer->mapFromScene(scenePosition)) && !isFolderContainerOwner()) {
            if (!dragToMainPageTimer.isActive()) {
                dragToMainPageTimer.setInterval(model()->dragToMainPageTimeout());
                dragToMainPageTimer.start();
            }
        } else {
            dragToMainPageTimer.stop();

            QSharedPointer<LauncherButton> button = buttonAt(position, model()->folderButtonOverlapEnterThreshold());
            bool draggingFolder = !model()->draggedButton().objectCast<SwipeLauncherFolderButton>().isNull();
            QSharedPointer<SwipeLauncherFolderButton> folderButton = button.objectCast<SwipeLauncherFolderButton>();
            bool overFolder = !folderButton.isNull();

            if (overFolder && !draggingFolder && !folderButton->isBeingRemoved()) {
                indicateFoldering(folderButton);
            } else {
                stopIndicatingFoldering();
                button = buttonAt(position);
            }

            // Distances from the current placeholder
            QPointF dragDistance;
            QPointF buttonDistance;
            if (model()->placeholderIndex() != -1) {
                dragDistance = position - model()->placeholderItem()->geometry().center();
                if (!button.isNull()) {
                    buttonDistance = button->geometry().center() - model()->placeholderItem()->geometry().center();
                }
            }

            if (!button.isNull() &&
                    (qAbs(dragDistance.x()) - model()->folderButtonOverlapExitThreshold() < qAbs(buttonDistance.x()) ||
                     qAbs(dragDistance.y()) - model()->folderButtonOverlapExitThreshold() < qAbs(buttonDistance.y())) &&
                    overFolder && !draggingFolder) {
                // The button has not passed the folder yet
                button.clear();
            } else if (qAbs(dragDistance.y()) > model()->placeholderItem()->geometry().height() * 1.5) {
                button = nearestButton(position);
            }

            if (!button.isNull()) {
                int buttonPosition = launcherButtonPosition(button->desktopEntry());
                if (placeholderPosition != -1 && buttonPosition >= placeholderPosition) {
                    buttonPosition--;
                }
                if (buttonPosition >= model()->placeholderIndex()) {
                    if (model()->placeholderIndex() != -1) {
                        buttonPosition++;
                    }
                }
                int index = buttonPosition;
                if (model()->placeholderIndex() != index) {
                    stopIndicatingFoldering();
                    model()->setPlaceholderIndex(index);
                }
            }
        }
    }
}

void SwipeLauncherPage::startDropIntoFolder()
{
    if (isButtonBeingDragged()) {
        QList<QSharedPointer<LauncherButton> > buttons(model()->launcherButtons());
        buttons.removeOne(model()->draggedButton());
        model()->setLauncherButtons(buttons);
        model()->setButtonBeingDroppedIntoFolder(model()->draggedButton());

        placeButton(QSharedPointer<LauncherButton>(NULL));
        resetDrag();
        model()->buttonBeingDroppedIntoFolder()->setEditMode(SwipeLauncherButtonModel::EditModeDroppedToFolder);
    }
}

bool SwipeLauncherPage::dragButtonToMainPage(bool dropButton)
{
    if (!model()->draggedButton().isNull()) {
        QList<QSharedPointer<LauncherButton> > buttons(model()->launcherButtons());
        buttons.removeOne(model()->draggedButton());
        model()->setLauncherButtons(buttons);

        placeButton(QSharedPointer<SwipeLauncherButton>());
        if (dropButton) {
            emit buttonDroppedOutOfFolder(model()->draggedButton());
            model()->draggedButton()->setDetached(false);
        } else {
            emit buttonDraggedOutOfFolder(model()->draggedButton());
        }
        resetDrag();
        return true;
    }
    return false;
}

void SwipeLauncherPage::placeButton(const QSharedPointer<LauncherButton> &button)
{
    if (!button.isNull()) {
        QList<QSharedPointer<LauncherButton> > buttons(model()->launcherButtons());
        buttons.removeOne(button);
        int index = model()->placeholderIndex();
        if (index < 0) {
            index = buttons.count();
        }
        buttons.insert(index, button);
        model()->setLauncherButtons(buttons);
    }
    model()->setPlaceholderIndex(-1);
    model()->setPlaceholderItem(QSharedPointer<MWidgetController>(NULL));
    placeholderPosition = -1;
}

QSharedPointer<LauncherButton> SwipeLauncherPage::nearestButton(const QPointF &position)
{
    QSharedPointer<LauncherButton> result;
    qreal minimumDistance = FLT_MAX;
    if (!model()->placeholderItem().isNull()) {
        minimumDistance = QLineF(position, model()->placeholderItem()->geometry().center()).length();
    }
    foreach (const QSharedPointer<LauncherButton> &button, model()->launcherButtons()) {
        QLineF line(position, button->geometry().center());
        qreal distance = line.length();
        if (distance < minimumDistance) {
            if (button != model()->draggedButton()) {
                result = button;
                minimumDistance = distance;
            }
        }
    }
    return result;
}

QSharedPointer<LauncherButton> SwipeLauncherPage::buttonAtScenePosition(const QPointF &scenePosition)
{
    return buttonAt(pannedWidget->mapFromScene(scenePosition));
}

QSharedPointer<LauncherButton> SwipeLauncherPage::buttonAt(const QPointF &position)
{
    QSharedPointer<LauncherButton> result;
    foreach (const QSharedPointer<LauncherButton> &button, model()->launcherButtons()) {
        if (button->geometry().contains(position) && button != model()->draggedButton()) {
            result = button;
            break;
        }
    }
    return result;
}

QSharedPointer<LauncherButton> SwipeLauncherPage::buttonAt(const QPointF &position, int margin)
{
    QSharedPointer<LauncherButton> result;
    foreach (const QSharedPointer<LauncherButton> &button, model()->launcherButtons()) {
        QRectF area = button->geometry().adjusted(-margin, -margin, margin, margin);
        if (area.contains(position) && button != model()->draggedButton()) {
            result = button;
            break;
        }
    }
    return result;
}

bool SwipeLauncherPage::updateButton(const QSharedPointer<MDesktopEntry> &entry)
{
    bool contains = LauncherPage::updateButton(entry);
    if (contains) {
        QSharedPointer<LauncherButton> updatedButton = button(entry->fileName());
        if (updatedButton->buttonState() == LauncherButtonModel::Closing) {
            static_cast<SwipeLauncherButton *>(updatedButton.data())->cancelClosing();
        }
    }
    return contains;
}

void SwipeLauncherPage::removeClosedButton()
{
    foreach (const QSharedPointer<LauncherButton> &button, model()->launcherButtons()) {
        if (button.data() == sender()) {
            LauncherPage::removeButton(button);
            emit buttonClosed(button->desktopEntry());
            break;
        }
    }
}

void SwipeLauncherPage::resetDrag()
{
    setButtonsEditMode(model()->editModeEnabled() ? SwipeLauncherButtonModel::EditModeEnabled : SwipeLauncherButtonModel::EditModeDisabled);
    model()->setDraggedButton(QSharedPointer<SwipeLauncherButton>());
    if (scene() != NULL && scene()->mouseGrabberItem() == this) {
        ungrabMouse();
    }
    stopIndicatingFoldering();
    dragToMainPageTimer.stop();
    emit buttonMoved(this);
}

void SwipeLauncherPage::setButtonsEditMode(SwipeLauncherButtonModel::EditModeState editMode)
{
    foreach (const QSharedPointer<LauncherButton> &button, model()->launcherButtons()) {
        SwipeLauncherButton *swipeButton = static_cast<SwipeLauncherButton *>(button.data());
        if (!swipeButton->isBeingRemoved()) {
            swipeButton->setEditMode(editMode);
        }
    }
}

void SwipeLauncherPage::setButtonsEditModeEnabled(bool enabled)
{
    foreach (QSharedPointer<LauncherButton> button, model()->launcherButtons()) {
        SwipeLauncherButton *swipeButton = static_cast<SwipeLauncherButton *>(button.data());
        if (swipeButton->isBeingRemoved()) {
            continue;
        }
        if (!enabled) {
            swipeButton->setEditMode(SwipeLauncherButtonModel::EditModeDisabled);
        } else if (swipeButton->editMode() == SwipeLauncherButtonModel::EditModeDisabled) {
            swipeButton->setEditMode(SwipeLauncherButtonModel::EditModeEnabled);
        }
    }
}

void SwipeLauncherPage::openFolder(const QString &directoryEntryPath)
{
    QSharedPointer<SwipeLauncherFolderButton> folderButton = button(directoryEntryPath).objectCast<SwipeLauncherFolderButton>();
    if (!folderButton.isNull()) {
        closeFolder();
        connect(folderButton.data(), SIGNAL(transformedPositionChanged()), this, SIGNAL(openFolderButtonTransformedPositionChanged()));
        setButtonsVisualMode(SwipeLauncherButtonModel::Background);
        folderButton->setVisualMode(SwipeLauncherButtonModel::OpenFolder);
        model()->setOpenFolderButton(folderButton);
        grabGesture(Qt::TapGesture);
    }
}

void SwipeLauncherPage::tapGestureEvent(QGestureEvent *event, QTapGesture *gesture)
{
    if (gesture->state() == Qt::GestureFinished) {
        if (model()->openFolderButton()) {
            if (!folderContainer->contentGeometry().contains(folderContainer->mapFromScene(gesture->position())) &&
                    MInputMethodState::instance()->inputMethodArea().isEmpty()) {
                closeFolder();
                event->accept();
            }
        } else if (model()->editModeEnabled()) {
            if (!isButtonBeingDragged() && MInputMethodState::instance()->inputMethodArea().isEmpty()) {
                bool buttonTapped = false;
                foreach (const QSharedPointer<LauncherButton> &button, model()->launcherButtons()) {
                    QRectF area(button->boundingRect() | button->childrenBoundingRect());
                    QPointF position = button->mapFromScene(gesture->position());
                    if (area.contains(position)) {
                        buttonTapped = true;
                        break;
                    }
                }
                if (!buttonTapped) {
                    emit tapGestureOnPage();
                    event->accept();
                }
            }
        }
    }
}

void SwipeLauncherPage::closeFolder()
{
    if (!model()->openFolderButton().isNull()) {
        disconnect(model()->openFolderButton().data(), SIGNAL(transformedPositionChanged()), this, SIGNAL(openFolderButtonTransformedPositionChanged()));
        if (!model()->editModeEnabled()) {
            ungrabGesture(Qt::TapGesture);
        }
        setButtonsVisualMode(SwipeLauncherButtonModel::Normal);
        if (!model()->buttonIndicatingFoldering().isNull()) {
            model()->buttonIndicatingFoldering()->setVisualMode(SwipeLauncherButtonModel::ActiveFolder);
        }
        model()->setOpenFolderButton(QSharedPointer<SwipeLauncherFolderButton>());
    }
}

void SwipeLauncherPage::setButtonsVisualMode(SwipeLauncherButtonModel::VisualModeState visualMode)
{
    foreach (QSharedPointer<LauncherButton> button, model()->launcherButtons()) {
        button.objectCast<SwipeLauncherButton>()->setVisualMode(visualMode);
    }
}

void SwipeLauncherPage::dropButtonIntoFolder()
{
    emit buttonDroppedToFolder(model()->buttonBeingDroppedIntoFolder(), model()->buttonIndicatingFoldering()->desktopEntry());
    model()->setButtonBeingDroppedIntoFolder(QSharedPointer<SwipeLauncherButton>());
    stopIndicatingFoldering();
}

void SwipeLauncherPage::indicateFoldering(const QSharedPointer<SwipeLauncherFolderButton> &folderButton)
{
    if (folderButton != model()->buttonIndicatingFoldering()) {
        stopIndicatingFoldering();
        model()->setButtonIndicatingFoldering(folderButton);
        model()->buttonIndicatingFoldering()->setVisualMode(SwipeLauncherButtonModel::ActiveFolder);
    }
}

void SwipeLauncherPage::stopIndicatingFoldering()
{
    if (!model()->buttonIndicatingFoldering().isNull() && model()->buttonBeingDroppedIntoFolder().isNull()) {
        model()->buttonIndicatingFoldering()->setVisualMode(SwipeLauncherButtonModel::Normal);
        model()->setButtonIndicatingFoldering(QSharedPointer<SwipeLauncherFolderButton>());
    }
}

void SwipeLauncherPage::removeButton(QSharedPointer<LauncherButton> button)
{
    if (placeholderPosition != model()->launcherButtons().indexOf(button)) {
        connect(button.data(), SIGNAL(closed()), this, SLOT(removeClosedButton()), Qt::UniqueConnection);
        button->setState(LauncherButtonModel::Closing);
    } else {
        LauncherPage::removeButton(button);
    }
}

void SwipeLauncherPage::setPositionIndicatorVisible(bool visible)
{
    if (!visible || !model()->openFolderButton().isNull()) {
        model()->setPositionIndicatorVisible(false);
        if (!model()->openFolderButton().isNull()) {
            model()->openFolderButton()->folderPage().staticCast<SwipeLauncherPage>()->setPositionIndicatorVisible(false);
        }
    } else {
        model()->setPositionIndicatorVisible(true);
    }
}

QSharedPointer<LauncherButton> SwipeLauncherPage::detachButton(const QString &desktopEntryPath)
{
    QSharedPointer<LauncherButton> detachedButton = button(desktopEntryPath);
    placeholderPosition = launcherButtonPosition(desktopEntryPath);
    if (!detachedButton.isNull()) {
        static_cast<SwipeLauncherButton *>(detachedButton.data())->setDetached(true);
        model()->setPlaceholderIndex(placeholderPosition);
    }
    return detachedButton;
}

void SwipeLauncherPage::updateData(const QList<const char *> &modifications)
{
    LauncherPage::updateData(modifications);

    const char *member;
    foreach (member, modifications) {
        if (member == SwipeLauncherPageModel::LauncherButtons) {
            emit buttonListChanged();
        } else if (member == SwipeLauncherPageModel::DraggedButton) {
            if (!model()->draggedButton().isNull()) {
                emit buttonDragStarted();
            } else {
                QTimer::singleShot(0, this, SIGNAL(buttonDragEnded()));
            }
        }
    }
}

void SwipeLauncherPage::panGestureEvent(QGestureEvent *event, QPanGesture *gesture)
{
    if (isButtonBeingDragged()) {
        event->accept(gesture);
    } else {
        event->ignore(gesture);
    }
}

void SwipeLauncherPage::mousePressEvent(QGraphicsSceneMouseEvent *event)
{
    LauncherPage::mousePressEvent(event);
    if (model()->editModeEnabled()) {
        pressPosition = event->scenePos();
    }
    event->ignore();
}

void SwipeLauncherPage::mouseMoveEvent(QGraphicsSceneMouseEvent *event)
{
    LauncherPage::mouseMoveEvent(event);
}

void SwipeLauncherPage::takeFolderContainer()
{
    folderContainer->setParentItem(pannedWidget);
}

bool SwipeLauncherPage::isButtonBeingDragged()
{
    return !model()->draggedButton().isNull();
}

void SwipeLauncherPage::setViewportClippingEnabled(bool enabled)
{
    model()->setViewportClippingEnabled(enabled);
}

void SwipeLauncherPage::resetViewportPosition()
{
    emit resetPositionRequested();
}

bool SwipeLauncherPage::isFolderContainerOwner()
{
    return folderContainer->parentItem() == pannedWidget;
}
