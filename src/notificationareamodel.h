#ifndef NOTIFICATIONAREAMODEL_H_
#define NOTIFICATIONAREAMODEL_H_

#include <MWidgetModel>

class MBanner;

typedef QList<MBanner *> BannerList;

class NotificationAreaModel : public MWidgetModel
{
    Q_OBJECT
    M_MODEL(NotificationAreaModel)

    M_MODEL_PROPERTY(BannerList, banners, Banners, true, BannerList())
    M_MODEL_PROPERTY(BannerList, bannersBeingRemoved, BannersBeingRemoved, true, BannerList())
};

#endif /* NOTIFICATIONAREAMODEL_H_ */
