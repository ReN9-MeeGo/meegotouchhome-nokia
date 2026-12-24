#ifndef NOTIFICATIONAREA_H_
#define NOTIFICATIONAREA_H_

#include <MWidgetController>
#include <QList>
#include "notificationareamodel.h"

class MBanner;
class NotificationAreaSink;

// sizeof 0x24
class NotificationArea : public MWidgetController
{
    Q_OBJECT
    M_CONTROLLER(NotificationArea)

public:
    NotificationArea(MWidget *parent = NULL);
    virtual ~NotificationArea();
    int notificationBannerCount() const;

signals:
    void notificationRemovalRequested(uint notificationId);
    void notificationGroupClearingRequested(uint groupId);
    void bannerClicked();
    void retranslateUiRequested();
    void notificationBannerCountChanged();

private slots:
    void addNotification(MBanner &notification);
    void moveNotification(MBanner &notification);
    void removeNotification(MBanner &notification);
    void removeAllRemovableBanners();
    void requestBannerRemoval(MBanner *banner, bool doDelete);
    void requestRemovableBannersRemoval();

protected:
    virtual void retranslateUi();

private:
    NotificationAreaSink *notificationAreaSink; // 0x1c
    QList<MBanner *> bannersToBeRemoved;        // 0x20
};

#endif /* NOTIFICATIONAREA_H_ */
