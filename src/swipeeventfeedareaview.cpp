#include "swipeeventfeedareaview.h"
#include <MAbstractWidgetAnimation>
#include <MButton>
#include <MDeviceProfile>
#include <MLabel>
#include <MLayout>
#include <MLinearLayoutPolicy>
#include <MRemoteAction>
#include <MSeparator>
#include <MStylableWidget>
#include <MTheme>
#include <MViewCreator>
#include <QDBusInterface>
#include <QGraphicsLinearLayout>
#include "eventfeeditemanimation.h"
#include "notificationarealayoutanimation.h"
#include "swipeeventfeedarea.h"

static const QString SYNC_SERVICE("com.meego.msyncd");
static const QString SYNC_PATH("/synchronizer");
static const QString SYNC_INTERFACE("com.meego.msyncd");

static const int MAXIMUM_FEED_ITEM_COUNT = 100;
static const int REFRESH_BUTTON_DISABLED_DURATION = 30000;
static const int MILLISECONDS_PER_MINUTE = 60000;

void SwipeEventFeedAreaView::addItems(SwipeEventFeedItemList items)
{
    foreach (SwipeEventFeedItem *item, items) {
        layoutPolicy->insertItem(insertItemId(item->timestamp().toMSecsSinceEpoch()), item);
    }
    updateHeaderVisibility();
    visibilityTimer.start(0);
}

int SwipeEventFeedAreaView::insertItemId(qlonglong id)
{
    // The ids are in ascending order, the newest item is at the top
    int index = 0;
    int position = 0;
    if (!itemIds.isEmpty()) {
        int lowerBound = qLowerBound(itemIds, id) - itemIds.begin();
        position = lowerBound;
        index = itemIds.count() - lowerBound;
    }
    itemIds.insert(position, id);
    return index;
}

void SwipeEventFeedAreaView::removeAnimatedItemFromLayout()
{
    MAbstractWidgetAnimation *animation = qobject_cast<MAbstractWidgetAnimation *>(sender());
    if (animation) {
        SwipeEventFeedItem *item = static_cast<SwipeEventFeedItem *>(animation->targetWidget());
        itemIds.removeOne(item->timestamp().toMSecsSinceEpoch());
        layout->removeItem(item);
        delete item;
        animation->deleteLater();
        visibilityTimer.start(0);
    }
}

SwipeEventFeedAreaView::SwipeEventFeedAreaView(SwipeEventFeedArea *controller) :
    MWidgetView(controller),
    controller(controller),
    unused10(NULL),
    headerContainer(new MStylableWidget),
    header(new MLabel),
    refreshButton(new MButton),
    headerVisible(false),
    autoUpdateInterval("/desktop/meego/event_feed/update_interval"),
    networkState("Internet.NetworkState")
{
    qRegisterMetaType<SwipeEventFeedItemList>("SwipeEventFeedItemList");
    refreshButtonTimer.setSingleShot(true);

    connect(controller, SIGNAL(itemsAdded(SwipeEventFeedItemList)), this, SLOT(addItems(SwipeEventFeedItemList)), Qt::DirectConnection);
    connect(controller, SIGNAL(itemsRemoved(SwipeEventFeedItemList)), this, SLOT(removeItems(SwipeEventFeedItemList)), Qt::DirectConnection);

    controller->setStyleName("Hidden");
    refreshButton->setStyleName("EventsButton");

    QGraphicsLinearLayout *mainLayout = new QGraphicsLinearLayout(Qt::Vertical);
    mainLayout->setContentsMargins(0, 0, 0, 0);
    mainLayout->setSpacing(0);
    controller->setLayout(mainLayout);

    headerContainer->setVisible(false);
    QGraphicsLinearLayout *headerLayout = new QGraphicsLinearLayout(Qt::Vertical);
    headerLayout->setContentsMargins(0, 0, 0, 0);
    headerLayout->setSpacing(0);
    headerContainer->setLayout(headerLayout);

    MSeparator *separator = new MSeparator;
    separator->setStyleName("CommonItemDividerInverted");
    header->setStyleName("EventsViewHeaderLabel");

    QGraphicsLinearLayout *titleLayout = new QGraphicsLinearLayout(Qt::Horizontal);
    titleLayout->setContentsMargins(0, 0, 0, 0);
    titleLayout->setSpacing(0);
    titleLayout->addItem(header);
    titleLayout->addStretch();
    titleLayout->addItem(refreshButton);
    headerLayout->addItem(separator);
    headerLayout->addItem(titleLayout);
    mainLayout->addItem(headerContainer);

    MWidget *itemContainer = new MWidget;
    mainLayout->addItem(itemContainer);
    mainLayout->addStretch();
    layout = new MLayout;
    itemContainer->setLayout(layout);
    layoutPolicy = new MLinearLayoutPolicy(layout, Qt::Vertical);
    layoutPolicy->setStyleName("NotificationAreaBannerLayoutPolicy");
    layoutPolicy->setContentsMargins(0, 0, 0, 0);
    layoutPolicy->setSpacing(0);
    layout->setPolicy(layoutPolicy);
    new NotificationAreaLayoutAnimation(layout, controller);

    retranslateView();
    connect(controller, SIGNAL(retranslateUiRequested()), this, SLOT(retranslateView()));

    connect(refreshButton, SIGNAL(clicked()), controller, SIGNAL(refreshFeedItemsRequested()));
    connect(refreshButton, SIGNAL(clicked()), this, SLOT(disableRefreshButton()));
    connect(refreshButton, SIGNAL(clicked()), this, SLOT(initiateSyncFWRefresh()));
    connect(refreshButton, SIGNAL(clicked()), this, SLOT(executeRefreshActions()));
    connect(&refreshButtonTimer, SIGNAL(timeout()), this, SLOT(enableRefreshButton()));

    refreshAutoUpdateTimer();
    updateNetworkAvailability();
    elapsedSinceUpdate.invalidate();
    connect(&autoUpdateTimer, SIGNAL(timeout()), refreshButton, SIGNAL(clicked()));
    connect(&autoUpdateInterval, SIGNAL(valueChanged()), this, SLOT(refreshAutoUpdateTimer()));
    connect(&autoUpdateTimer, SIGNAL(timeout()), this, SLOT(restartElapsedSinceUpdateTimer()));
    connect(&networkState, SIGNAL(valueChanged()), this, SLOT(updateNetworkAvailability()));

    headerAnimation = qobject_cast<MAbstractWidgetAnimation *>(MTheme::animation("MWidgetZoomAnimation"));

    visibilityTimer.setSingleShot(true);
    connect(&visibilityTimer, SIGNAL(timeout()), this, SLOT(updateItemVisibility()));
    connect(controller->parentItem()->toGraphicsObject(), SIGNAL(yChanged()), this, SLOT(updateItemVisibility()));
    connect(controller, SIGNAL(yChanged()), this, SLOT(updateItemVisibility()));
}

void SwipeEventFeedAreaView::updateNetworkAvailability()
{
    QString network = networkState.value().toString();
    if (network == "connected") {
        if (autoUpdateTimer.interval() > 0) {
            if (elapsedSinceUpdate.isValid() && elapsedSinceUpdate.hasExpired(autoUpdateTimer.interval())) {
                refreshButton->click();
                refreshAutoUpdateTimer();
            } else {
                autoUpdateTimer.start(autoUpdateTimer.interval() - (elapsedSinceUpdate.isValid() ? elapsedSinceUpdate.elapsed() : 0));
                connect(&autoUpdateTimer, SIGNAL(timeout()), this, SLOT(refreshAutoUpdateTimer()), Qt::UniqueConnection);
            }
        }
    } else {
        autoUpdateTimer.stop();
    }
}

void SwipeEventFeedAreaView::removeItems(SwipeEventFeedItemList items)
{
    foreach (SwipeEventFeedItem *item, items) {
        EventFeedItemAnimation *animation = new EventFeedItemAnimation;
        connect(animation, SIGNAL(finished()), this, SLOT(removeAnimatedItemFromLayout()));
        animation->setTransitionDirection(MAbstractWidgetAnimation::Out);
        animation->setTargetWidget(item);
        animation->start();
    }
    updateHeaderVisibility();
}

void SwipeEventFeedAreaView::applyStyle()
{
    MWidgetView::applyStyle();
    if (!autoUpdateInterval.value().canConvert(QVariant::UInt)) {
        autoUpdateInterval.set(style()->autoUpdateDefaultInterval());
        refreshAutoUpdateTimer();
    }
}

void SwipeEventFeedAreaView::refreshAutoUpdateTimer()
{
    disconnect(&autoUpdateTimer, SIGNAL(timeout()), this, SLOT(refreshAutoUpdateTimer()));

    uint minutes = 0;
    if (autoUpdateInterval.value().canConvert(QVariant::UInt) && (minutes = autoUpdateInterval.value().toUInt()) > 0) {
        autoUpdateTimer.setInterval(minutes * MILLISECONDS_PER_MINUTE);
        if (networkState.value().toString() == "connected") {
            autoUpdateTimer.start();
        }
        elapsedSinceUpdate.restart();
    } else {
        autoUpdateTimer.stop();
        autoUpdateTimer.setInterval(0);
        elapsedSinceUpdate.invalidate();
    }
}

void SwipeEventFeedAreaView::retranslateView()
{
    //% "Feeds"
    header->setText(qtTrId("qtn_home_events_feed_title"));
    //% "Refresh"
    refreshButton->setText(qtTrId("qtn_home_events_feed_refresh"));
}

void SwipeEventFeedAreaView::updateHeaderVisibility()
{
    bool visible = layoutPolicy->count() > 0;
    if (headerVisible != visible && visible) {
        setEventFeedHeaderVisible(true);
        if (headerAnimation) {
            disconnect(headerAnimation, SIGNAL(finished()), this, NULL);
            headerAnimation->setTargetWidget(headerContainer);
            headerAnimation->setProperty("origin", headerContainer->rect().center());
            headerAnimation->setTransitionDirection(MAbstractWidgetAnimation::In);
            headerAnimation->start();
        }
    }
}

void SwipeEventFeedAreaView::setEventFeedHeaderVisible(bool visible)
{
    headerVisible = visible;
    headerContainer->setVisible(visible);
    controller->setStyleName(visible ? "" : "Hidden");
}

void SwipeEventFeedAreaView::initiateSyncFWRefresh()
{
    QDBusInterface interface(SYNC_SERVICE, SYNC_PATH, SYNC_INTERFACE);
    interface.call(QDBus::NoBlock, "startSync", "events");
}

void SwipeEventFeedAreaView::updateItemVisibility()
{
    QRectF screen(QPointF(), MDeviceProfile::instance()->resolution());
    int count = layoutPolicy->count();
    for (int i = 0; i < count; i++) {
        MWidget *item = static_cast<MWidget *>(layoutPolicy->itemAt(i));
        // Count an item that is still moving at both its current and its final place
        QRectF rect(-controller->geometry().width(), 0, controller->geometry().width() * 3, item->size().height());
        QRectF finalRect = rect.adjusted(0, -item->transform().dy(), 0, -item->transform().dy());
        QRectF sceneRect = item->mapToScene(rect.united(finalRect)).boundingRect();
        item->setVisible(screen.intersects(sceneRect));
    }
}

SwipeEventFeedAreaView::~SwipeEventFeedAreaView()
{
    delete headerAnimation;
}

void SwipeEventFeedAreaView::restartElapsedSinceUpdateTimer()
{
    elapsedSinceUpdate.restart();
}

void SwipeEventFeedAreaView::setupModel()
{
    MWidgetView::setupModel();
    model()->setMaximumFeedItemCount(MAXIMUM_FEED_ITEM_COUNT);
}

void SwipeEventFeedAreaView::updateData(const QList<const char *> &modifications)
{
    MWidgetView::updateData(modifications);
}

void SwipeEventFeedAreaView::disableRefreshButton()
{
    refreshButtonTimer.start(REFRESH_BUTTON_DISABLED_DURATION);
    refreshButton->setEnabled(false);
}

void SwipeEventFeedAreaView::enableRefreshButton()
{
    refreshButton->setEnabled(true);
}

void SwipeEventFeedAreaView::executeRefreshActions()
{
    foreach (const QString &action, model()->refreshActions()) {
        MRemoteAction(action).trigger();
    }
}

M_REGISTER_VIEW_NEW(SwipeEventFeedAreaView, SwipeEventFeedArea)
