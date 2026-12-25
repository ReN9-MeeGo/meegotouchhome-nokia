#ifndef WIDGETNOTIFICATIONSINK_H_
#define WIDGETNOTIFICATIONSINK_H_

#include <notificationsink.h>
#include <notification.h>
#include <MBanner>
#include <QHash>

// sizeof 0xc
class WidgetNotificationSink : public NotificationSink
{
    Q_OBJECT

public:
    WidgetNotificationSink();

    //! Names of the banner properties
    static const char *USER_REMOVABLE_PROPERTY;
    static const char *NOTIFICATION_ID_PROPERTY;
    static const char *GROUP_ID_PROPERTY;

private slots:
    void infoBannerClicked();

protected:
    static bool determineUserRemovability(const NotificationParameters &parameters);
    MBanner *createInfoBanner(const Notification &notification);
    MBanner *createInfoBanner(Notification::NotificationType type, uint groupId, const NotificationParameters &parameters);
    void updateActions(MBanner *infoBanner, const NotificationParameters &parameters);
    void updateImage(MBanner *infoBanner, const NotificationParameters &parameters);
    QString infoBannerTitleText(const NotificationParameters &parameters);
    QString infoBannerSubtitleText(const NotificationParameters &parameters);
};

#endif /* WIDGETNOTIFICATIONSINK_H_ */
