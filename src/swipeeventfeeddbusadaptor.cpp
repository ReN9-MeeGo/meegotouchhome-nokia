#include "swipeeventfeeddbusadaptor.h"
#include "swipeeventfeedarea.h"

SwipeEventFeedDBusAdaptor::SwipeEventFeedDBusAdaptor(QObject *parent) :
    QDBusAbstractAdaptor(parent)
{
    setAutoRelaySignals(true);
}

SwipeEventFeedDBusAdaptor::~SwipeEventFeedDBusAdaptor()
{
}

qlonglong SwipeEventFeedDBusAdaptor::addItem(const QMap<QString, QVariant> &parameters)
{
    return static_cast<SwipeEventFeedArea *>(parent())->addItem(parameters);
}

void SwipeEventFeedDBusAdaptor::addRefreshAction(const QString &action)
{
    static_cast<SwipeEventFeedArea *>(parent())->addRefreshAction(action);
}

void SwipeEventFeedDBusAdaptor::removeItem(qlonglong id)
{
    static_cast<SwipeEventFeedArea *>(parent())->removeItem(id);
}

void SwipeEventFeedDBusAdaptor::removeItemsBySourceName(const QString &sourceName)
{
    static_cast<SwipeEventFeedArea *>(parent())->removeItemsBySourceName(sourceName);
}

void SwipeEventFeedDBusAdaptor::updateItem(qlonglong id, const QMap<QString, QVariant> &parameters)
{
    static_cast<SwipeEventFeedArea *>(parent())->updateItem(id, parameters);
}
