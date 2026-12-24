#ifndef NOTIFICATIONAREASINK_H_
#define NOTIFICATIONAREASINK_H_

#include "widgetnotificationsink.h"

// sizeof 0x20
class NotificationAreaSink : public WidgetNotificationSink
{
    Q_OBJECT

public:
    NotificationAreaSink();
    virtual ~NotificationAreaSink();

signals:
    void addNotification(MBanner &notification);
    void removeNotification(MBanner &notification);
    void updateNotification(MBanner &banner);
    void bannerClicked();

public slots:
    void registerSink();

private slots:
    virtual void addGroup(uint groupId, const NotificationParameters &parameters);
    virtual void removeGroup(uint groupId);
    virtual void addNotification(const Notification &notification);
    virtual void removeNotification(uint notificationId);
    void notificationBannerDestroyed(QObject *obj);

private:
    void setupInfoBanner(MBanner *infoBanner, const NotificationParameters &parameters);

    QHash<uint, MBanner *> notificationIdToMBanner; // 0xc
    QHash<uint, NotificationParameters> notificationGroupParameters; // 0x10
    QHash<uint, MBanner *> groupIdToMBanner;        // 0x14
    QHash<uint, uint> notificationCountOfGroup;     // 0x18
    QHash<uint, uint> notificationIdToGroupId;      // 0x1c
};

#endif /* NOTIFICATIONAREASINK_H_ */
