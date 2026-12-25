#include "swipeeventfeeditem.h"
#include <MAction>
#include <MApplication>
#include <MLocale>
#include <MObjectMenu>
#include <MRemoteAction>
#include <MSceneManager>
#include <MWidgetCreator>
#include <QGestureEvent>
#include <QTapAndHoldGesture>
#include <duicontrolpanelif.h>
#include "homewindowmonitor.h"
M_REGISTER_WIDGET(SwipeEventFeedItem)

void SwipeEventFeedItem::setUrl(const QString &url)
{
    contentAction.clear();
    url_.clear();

    if (!url.isEmpty()) {
        remoteAction.clear();
        action_.clear();

        ContentAction::Action defaultAction = ContentAction::Action::defaultActionForScheme(url);
        if (defaultAction.isValid()) {
            url_ = url;
            contentAction = QSharedPointer<ContentAction::Action>(new ContentAction::Action(defaultAction));
        }
    }
}

void SwipeEventFeedItem::setAction(const QString &action)
{
    remoteAction.clear();
    action_.clear();

    if (contentAction.isNull() && !action.isEmpty()) {
        action_ = action;
        remoteAction = QSharedPointer<MRemoteAction>(new MRemoteAction(action));
        remoteAction->setVisible(false);
    }
}

SwipeEventFeedItem::~SwipeEventFeedItem()
{
}

// Lets the text keep its own direction inside another text
static QString isolateDirection(const QString &text)
{
    return QChar(MLocale::directionForText(text) == Qt::RightToLeft ? 0x202B : 0x202A) + text + QChar(0x202C);
}

void SwipeEventFeedItem::tapAndHoldGestureEvent(QGestureEvent *event, QTapAndHoldGesture *gesture)
{
    if (gesture->state() == Qt::GestureFinished) {
        MObjectMenu *menu = new MObjectMenu(NULL);
        menu->setObjectName("EventFeedItemObjectMenu");

        MAction *clearAction = new MAction(qtTrId("qtn_home_events_remove").arg(isolateDirection(model()->sourceDisplayName())), menu);
        clearAction->setObjectName("EventFeedItemObjectMenuActionClear");
        clearAction->setLocation(MAction::ObjectMenuLocation);
        connect(clearAction, SIGNAL(triggered()), this, SLOT(removeEventsActionTriggered()));

        MAction *settingsAction = new MAction(qtTrId("qtn_comm_settings"), menu);
        settingsAction->setObjectName("EventFeedItemObjectMenuActionSettings");
        settingsAction->setLocation(MAction::ObjectMenuLocation);
        connect(settingsAction, SIGNAL(triggered()), this, SLOT(showSettings()));

        menu->addAction(clearAction);
        menu->addAction(settingsAction);
        sceneManager()->appearSceneWindow(menu, MSceneWindow::DestroyWhenDone);
        connect(HomeWindowMonitor::instance(), SIGNAL(anyWindowOnTopOfOwnWindow(WindowInfo)), menu, SLOT(dismiss()));

        emit stopPagedPanningRequested();
    }
    event->accept(gesture);
}

void SwipeEventFeedItem::showSettings()
{
    DuiControlPanelIf controlPanel;
    if (controlPanel.isValid()) {
        controlPanel.categoryPage("qtn_home_events_settings_title");
    }
}

SwipeEventFeedItem::SwipeEventFeedItem(QGraphicsItem *parent) :
    MWidgetController(new SwipeEventFeedItemModel, parent)
{
    connect(this, SIGNAL(clicked()), this, SLOT(triggerAction()));
    connect(this, SIGNAL(stopPagedPanningRequested()), qApp, SIGNAL(stopPagedPanningRequested()));

    grabGestureWithCancelPolicy(Qt::TapAndHoldGesture, Qt::DontStartGestureOnChildren, MWidget::MouseEventCancelOnGestureFinished);
    ungrabGesture(Qt::PanGesture);
    ungrabGesture(Qt::TapGesture);
    ungrabGesture(Qt::PinchGesture);
    ungrabGesture(Qt::SwipeGesture);
}

void SwipeEventFeedItem::removeEventsActionTriggered()
{
    emit clearRelatedItemsRequested(this);
}

void SwipeEventFeedItem::setIcon(const QString &icon)
{
    model()->setIcon(icon);
}

const QString &SwipeEventFeedItem::icon() const
{
    return model()->icon();
}

void SwipeEventFeedItem::setTitle(const QString &title)
{
    model()->setTitle(title);
}

const QString &SwipeEventFeedItem::title() const
{
    return model()->title();
}

void SwipeEventFeedItem::setBody(const QString &body)
{
    model()->setBody(body);
}

const QString &SwipeEventFeedItem::body() const
{
    return model()->body();
}

void SwipeEventFeedItem::setSourceName(const QString &sourceName)
{
    model()->setSourceName(sourceName);
}

const QString &SwipeEventFeedItem::sourceName() const
{
    return model()->sourceName();
}

void SwipeEventFeedItem::setSourceDisplayName(const QString &sourceDisplayName)
{
    model()->setSourceDisplayName(sourceDisplayName);
}

const QString &SwipeEventFeedItem::sourceDisplayName() const
{
    return model()->sourceDisplayName();
}

void SwipeEventFeedItem::setImageList(const SwipeEventFeedItemModel::ImageItemList &imageList)
{
    model()->setImageList(imageList);
}

const SwipeEventFeedItemModel::ImageItemList &SwipeEventFeedItem::imageList() const
{
    return model()->imageList();
}

void SwipeEventFeedItem::setTimestamp(const QDateTime &timestamp)
{
    model()->setTimestamp(timestamp);
}

const QDateTime &SwipeEventFeedItem::timestamp() const
{
    return model()->timestamp();
}

void SwipeEventFeedItem::setFooter(const QString &footer)
{
    model()->setFooter(footer);
}

const QString &SwipeEventFeedItem::footer() const
{
    return model()->footer();
}

void SwipeEventFeedItem::triggerAction()
{
    if (contentAction) {
        contentAction->trigger();
    } else if (remoteAction) {
        remoteAction->trigger();
    }
}

const QString &SwipeEventFeedItem::url() const
{
    return url_;
}

const QString &SwipeEventFeedItem::action() const
{
    return action_;
}
