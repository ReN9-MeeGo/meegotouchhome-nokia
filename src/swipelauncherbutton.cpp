#include "swipelauncherbutton.h"
#include <MLabel>
#include <QDBusInterface>
#include <QDir>
#include <QFile>
#include <QGraphicsSceneMouseEvent>
#include "swipelauncher.h"
#include <MWidgetCreator>
M_REGISTER_WIDGET(SwipeLauncherButton)

void SwipeLauncherButton::updateRemovability()
{
    bool isLocal = model()->desktopEntry()->fileName().startsWith(SwipeLauncher::localApplicationsPath());
    model()->setRemovable((isLocal && model()->desktopEntry()->type() == "Link") ||
                          (!model()->packageName().isEmpty() && model()->packageRemovable()));
}

void SwipeLauncherButton::uninstall()
{
    if (model()->removable()) {
        if (model()->desktopEntry()->type() == "Link") {
            QString icon = model()->desktopEntry()->icon();
            if (!QDir::isRelativePath(icon)) {
                QFile::remove(icon);
            }
            QFile::remove(model()->desktopEntry()->fileName());
        } else {
            const QString &packageName = model()->packageName();
            if (!packageName.isEmpty()) {
                QDBusInterface interface("com.nokia.package_manager_install_ui",
                                         "/com/nokia/package_manager_install_ui",
                                         "com.nokia.package_manager_install_ui",
                                         QDBusConnection::sessionBus());
                interface.call("uninstall", packageName);
            }
        }
    }
}

SwipeLauncherButton::SwipeLauncherButton(const QSharedPointer<MDesktopEntry> &entry, MWidget *parent, LauncherButtonModel *model) :
    LauncherButton(entry, parent, model),
    detached(false)
{
}

SwipeLauncherButton::~SwipeLauncherButton()
{
}

void SwipeLauncherButton::setEditMode(SwipeLauncherButtonModel::EditModeState editMode)
{
    model()->setEditMode(editMode);
    if (editMode == SwipeLauncherButtonModel::EditModeBeingDragged) {
        setZValue(1);
    }
}

void SwipeLauncherButton::updateData(const QList<const char *> &modifications)
{
    LauncherButton::updateData(modifications);

    const char *member;
    foreach (member, modifications) {
        if (member == LauncherButtonModel::PackageName || member == LauncherButtonModel::PackageRemovable) {
            updateRemovability();
        }
    }
}

void SwipeLauncherButton::mousePressEvent(QGraphicsSceneMouseEvent *event)
{
    if (model()->editMode() == SwipeLauncherButtonModel::EditModeDisabled) {
        LauncherButton::mousePressEvent(event);
    } else {
        event->ignore();
    }
}

SwipeLauncherButtonModel::EditModeState SwipeLauncherButton::editMode()
{
    return model()->editMode();
}

void SwipeLauncherButton::setDetached(bool detached)
{
    if (this->detached != detached) {
        if (detached) {
            originalParent = parentItem();
            QGraphicsWidget *launcher = parentWidget();
            while (launcher != NULL && qobject_cast<SwipeLauncher *>(launcher) == NULL) {
                launcher = launcher->parentWidget();
            }
            if (launcher != NULL) {
                setTransform(QTransform());
                setPos(mapToItem(launcher, QPointF(0, 0)));
                setParentItem(launcher);
            }
            this->detached = true;
        } else {
            this->detached = false;
            setPos(originalParent->mapFromItem(parentItem(), pos()));
            setParentItem(originalParent);
            LauncherButton::setGeometry(QRectF(pos(), size()));
        }
    }
}

QVariant SwipeLauncherButton::itemChange(GraphicsItemChange change, const QVariant &value)
{
    if (detached) {
        if (change == ItemTransformChange) {
            return QTransform();
        } else if (change == ItemVisibleChange) {
            return true;
        } else if (change == ItemParentChange) {
            originalParent = value.value<QGraphicsItem *>();
            return QVariant::fromValue(parentItem());
        }
    }

    if (change == ItemPositionHasChanged) {
        return QGraphicsItem::itemChange(change, value);
    } else if (change == ItemTransformChange) {
        emit transformedPositionChanged();
    }

    return LauncherButton::itemChange(change, value);
}

void SwipeLauncherButton::setGeometry(const QRectF &rect)
{
    if (detached) {
        QGraphicsLayoutItem::setGeometry(rect);
    } else {
        LauncherButton::setGeometry(rect);
    }
}

void SwipeLauncherButton::setState(LauncherButtonModel::State state)
{
    if (state == LauncherButtonModel::Closing) {
        stateBeforeClosing = model()->buttonState();
    }
    LauncherButton::setState(state);
}

void SwipeLauncherButton::cancelClosing()
{
    if (model()->buttonState() == LauncherButtonModel::Closing) {
        model()->setButtonState(stateBeforeClosing);
    }
}

qreal SwipeLauncherButton::labelHeight() const
{
    MLabel *buttonLabel = label();
    return buttonLabel != NULL ? buttonLabel->size().height() : 0;
}

MLabel *SwipeLauncherButton::label() const
{
    MLabel *label = NULL;
    foreach (QGraphicsItem *item, childItems()) {
        label = qobject_cast<MLabel *>(item->toGraphicsObject());
        break;
    }
    return label;
}

const MWidgetView *SwipeLauncherButton::buttonView() const
{
    return view();
}

void SwipeLauncherButton::setVisualMode(SwipeLauncherButtonModel::VisualModeState visualMode)
{
    model()->setVisualMode(visualMode);
}

bool SwipeLauncherButton::isBeingRemoved() const
{
    return buttonState() == LauncherButtonModel::Closing || buttonState() == LauncherButtonModel::Uninstall;
}
