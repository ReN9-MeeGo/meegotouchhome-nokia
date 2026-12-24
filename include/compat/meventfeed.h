// PROVISIONAL: the SDK's meventfeed.h plus removeItem(), which PR1.3's
// libmeegotouchevents.so.1 exports and the SDK header does not have yet.
#ifndef MEVENTFEED_H_
#define MEVENTFEED_H_

#include <meventfeedproxy.h>

class MEventFeed
{
    MEventFeed();
    virtual ~MEventFeed();

    MEventFeedProxy proxy;

public:
    static MEventFeed *instance();
    qlonglong addItem(const QString &icon, const QString &title, const QString &body,
                      const QStringList &imageList, const QDateTime &timestamp, const QString &footer,
                      bool video, const QUrl &url, const QString &sourceName,
                      const QString &sourceDisplayName);
    void removeItemsBySourceName(const QString &sourceName);
    void removeItem(qlonglong id);
};

#endif
