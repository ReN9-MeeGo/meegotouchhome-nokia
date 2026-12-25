/***************************************************************************
**
** Copyright (C) 2010 Nokia Corporation and/or its subsidiary(-ies).
** All rights reserved.
** Contact: Nokia Corporation (directui@nokia.com)
**
** This file is part of systemui.
**
** If you have questions regarding the use of this file, please contact
** Nokia at directui@nokia.com.
**
** This library is free software; you can redistribute it and/or
** modify it under the terms of the GNU Lesser General Public
** License version 2.1 as published by the Free Software Foundation
** and appearing in the file LICENSE.LGPL included in the packaging
** of this file.
**
****************************************************************************/

#include "notificationarea.h"
#include "notificationareasink.h"
#include <MBanner>

//! Newer banners come first
static bool isNewerBanner(MBanner *first, MBanner *second)
{
    return first->bannerTimeStamp() > second->bannerTimeStamp();
}

NotificationArea::NotificationArea(MWidget *parent) :
    MWidgetController(new NotificationAreaModel, parent),
    notificationAreaSink(new NotificationAreaSink)
{
    // Connect notification signals
    connect(notificationAreaSink, SIGNAL(addNotification(MBanner &)), this, SLOT(addNotification(MBanner &)));
    connect(notificationAreaSink, SIGNAL(removeNotification(MBanner &)), this, SLOT(removeNotification(MBanner &)));
    connect(notificationAreaSink, SIGNAL(updateNotification(MBanner &)), this, SLOT(moveNotification(MBanner &)));
    connect(notificationAreaSink, SIGNAL(bannerClicked()), this, SIGNAL(bannerClicked()));
    connect(this, SIGNAL(notificationRemovalRequested(uint)), notificationAreaSink, SIGNAL(notificationRemovalRequested(uint)));
    connect(this, SIGNAL(notificationGroupClearingRequested(uint)), notificationAreaSink, SIGNAL(notificationGroupClearingRequested(uint)));
    notificationAreaSink->registerSink();
}

NotificationArea::~NotificationArea()
{
    delete notificationAreaSink;
}

void NotificationArea::moveNotification(MBanner &notification)
{
    QList<MBanner *> banners(model()->banners());
    banners.removeOne(&notification);
    QList<MBanner *>::iterator position = qLowerBound(banners.begin(), banners.end(), &notification, isNewerBanner);
    banners.insert(position, &notification);
    model()->setBanners(banners);
    emit notificationBannerCountChanged();
}

void NotificationArea::addNotification(MBanner &notification)
{
    // Put the notification into the model of the notification area
    QList<MBanner *> banners(model()->banners());
    QList<MBanner *>::iterator position = qLowerBound(banners.begin(), banners.end(), &notification, isNewerBanner);
    banners.insert(position, &notification);
    model()->setBanners(banners);
    emit notificationBannerCountChanged();
}

void NotificationArea::removeNotification(MBanner &notification)
{
    // Remove the notification from the model of the notification area
    QList<MBanner *> banners(model()->banners());
    if (banners.removeOne(&notification)) {
        model()->setBanners(banners);
        emit notificationBannerCountChanged();
    }
}

void NotificationArea::removeAllRemovableBanners()
{
    if (model()->bannersBeingRemoved().isEmpty()) {
        QList<MBanner *> removableBanners;
        QList<MBanner *> remainingBanners;
        foreach(MBanner *banner, model()->banners()) {
            if (banner->property(WidgetNotificationSink::USER_REMOVABLE_PROPERTY).toBool()) {
                removableBanners.append(banner);
            } else {
                remainingBanners.append(banner);
            }
        }

        if (removableBanners.count() == 1) {
            requestBannerRemoval(removableBanners.at(0), false);
        } else {
            model()->setBannersBeingRemoved(removableBanners);
            model()->setBanners(remainingBanners);
        }
    }
}

void NotificationArea::requestRemovableBannersRemoval()
{
    foreach(MBanner *banner, model()->bannersBeingRemoved()) {
        requestBannerRemoval(banner, true);
    }
    model()->setBannersBeingRemoved(QList<MBanner *>());
}

void NotificationArea::requestBannerRemoval(MBanner *banner, bool doDelete)
{
    // Get the notification ID from the info banner
    bool ok = false;
    uint notificationId = banner->property(WidgetNotificationSink::NOTIFICATION_ID_PROPERTY).toUInt(&ok);
    if (ok) {
        // Request notification removal
        emit notificationRemovalRequested(notificationId);
    } else {
        uint groupId = banner->property(WidgetNotificationSink::GROUP_ID_PROPERTY).toUInt(&ok);
        if (ok) {
            // Request notification group clearing
            emit notificationGroupClearingRequested(groupId);
        }
    }
    if (ok && doDelete) {
        delete banner;
    }
}

void NotificationArea::retranslateUi()
{
    emit retranslateUiRequested();
}

int NotificationArea::bannerCount()
{
    return model()->banners().count();
}

// objdiff-rename: T.* T_qLowerBoundHelper_MBanner
