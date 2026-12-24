#include "swipeeventsview.h"
#include <MApplicationExtensionArea>
#include <MBasicLayoutAnimation>
#include <MLayout>
#include <MLinearLayoutPolicy>
#include <MPositionIndicator>
#include <MStylableWidget>
#include <MViewCreator>
#include <QDBusConnection>
#include <QGraphicsLinearLayout>
#include <QTimer>
#include <calendarinterface.h>
#include "date.h"
#include "notificationarea.h"
#include "panningwatcher.h"
#include "simapplication.h"
#include "swipeeventfeedarea.h"
#include "swipeeventfeeddbusadaptor.h"
#include "swipeevents.h"
#include "swipepannableviewport.h"

static const QString EVENT_FEED_SERVICE("com.nokia.home.EventFeed");
static const QString EVENT_FEED_PATH("/eventfeed");

void SwipeEventsView::launchCalendar()
{
    CalendarInterface calendar("");
    calendar.open(QStringList());
}

static MApplicationExtensionArea *createWeatherExtensionArea()
{
    MApplicationExtensionArea *area = new MApplicationExtensionArea("com.nokia.home.EventsExtensionInterface/1.0");
    area->setObjectName("WeatherExtensionArea");
    // Only the weather application, and not as an in-process extension
    area->setInProcessFilter(QRegExp("$^"));
    area->setOutOfProcessFilter(QRegExp("/events-weather.desktop$"));
    area->init();
    return area;
}

SwipeEventsView::SwipeEventsView(SwipeEvents *controller) :
    MWidgetView(controller),
    viewport(new SwipePannableViewport)
{
    Date *date = new Date;
    connect(date, SIGNAL(clicked()), this, SLOT(launchCalendar()));

    QGraphicsLinearLayout *headerLayout = new QGraphicsLinearLayout(Qt::Horizontal);
    headerLayout->setContentsMargins(0, 0, 0, 0);
    headerLayout->setSpacing(0);
    headerLayout->addItem(date);
    headerLayout->addItem(createWeatherExtensionArea());

    eventFeedArea = new SwipeEventFeedArea;

    MLayout *layout = new MLayout;
    MLinearLayoutPolicy *policy = new MLinearLayoutPolicy(layout, Qt::Vertical);
    policy->setContentsMargins(0, 0, 0, 0);
    policy->setSpacing(0);
    policy->addItem(headerLayout);
    policy->addItem(new SIMApplication);
    notificationArea = new NotificationArea;
    policy->addItem(notificationArea);
    policy->addItem(eventFeedArea);
    policy->addStretch();

    MStylableWidget *widget = new MStylableWidget;
    widget->setStyleName("SwipeEventsWidget");
    widget->setLayout(layout);

    viewport->setWidget(widget);
    viewport->setObjectName("SwipePage");
    viewport->positionIndicator()->setStyleName("CommonPositionIndicatorInverted");
    connect(controller, SIGNAL(resetPositionRequested()), this, SLOT(resetViewportPosition()));

    QGraphicsLinearLayout *mainLayout = new QGraphicsLinearLayout(Qt::Vertical);
    mainLayout->setContentsMargins(0, 0, 0, 0);
    mainLayout->setSpacing(0);
    mainLayout->addItem(viewport);
    controller->setLayout(mainLayout);

    connect(viewport->panningWatcher(), SIGNAL(panningStateChanged(bool)), this, SLOT(updateIndicatorVisibility(bool)));

    QTimer::singleShot(4000, eventFeedArea, SLOT(restoreItems()));

    QDBusConnection::sessionBus().registerService(EVENT_FEED_SERVICE);
    QDBusConnection::sessionBus().registerObject(EVENT_FEED_PATH, eventFeedArea);
    SwipeEventFeedDBusAdaptor *adaptor = new SwipeEventFeedDBusAdaptor(eventFeedArea);
    connect(eventFeedArea, SIGNAL(refreshFeedItemsRequested()), adaptor, SIGNAL(refreshRequested()));

    checkEventsViewEmptyState();
    connect(eventFeedArea, SIGNAL(itemsAdded(SwipeEventFeedItemList)), this, SLOT(checkEventsViewEmptyState()));
    connect(eventFeedArea, SIGNAL(itemsRemoved(SwipeEventFeedItemList)), this, SLOT(checkEventsViewEmptyState()));
    connect(notificationArea, SIGNAL(notificationBannerCountChanged()), this, SLOT(checkEventsViewEmptyState()));

    MBasicLayoutAnimation *animation = new MBasicLayoutAnimation(layout);
    animation->setObjectName("NotificationLayoutAnimation");
}

SwipeEventsView::~SwipeEventsView()
{
}

void SwipeEventsView::updateIndicatorVisibility(bool visible)
{
    if (visible) {
        model()->setPositionIndicatorVisible(visible);
    }
}

void SwipeEventsView::updateData(const QList<const char *> &modifications)
{
    MWidgetView::updateData(modifications);

    foreach (const char *member, modifications) {
        if (member == SwipeEventsModel::PositionIndicatorVisible) {
            viewport->positionIndicator()->setEnabled(model()->positionIndicatorVisible());
            if (model()->positionIndicatorVisible()) {
                viewport->positionIndicator()->setRange(viewport->range());
            }
        }
    }
}

void SwipeEventsView::checkEventsViewEmptyState()
{
    if (eventFeedArea->itemCount() > 0 || notificationArea->notificationBannerCount() > 0) {
        if (viewport->panDirection() != Qt::Vertical) {
            viewport->setPanDirection(Qt::Vertical);
        }
    } else {
        if (viewport->panDirection() != 0) {
            viewport->setPanDirection(0);
        }
    }
}

void SwipeEventsView::resetViewportPosition()
{
    viewport->setPosition(QPointF());
}

M_REGISTER_VIEW_NEW(SwipeEventsView, SwipeEvents)
