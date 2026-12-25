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

#include "notificationareasink.h"
#include <notificationsinkadaptor.h>
#include <MBanner>
#include <QDBusServiceWatcher>

//! D-Bus names of the notification manager
static const QString NOTIFICATION_MANAGER_SERVICE = "com.meego.core.MNotificationManager";
static const QString NOTIFICATION_MANAGER_PATH = "/notificationsinkmanager";
static const QString NOTIFICATION_MANAGER_INTERFACE = "com.meego.core.MNotificationManager";

//! D-Bus names of this sink
static const QString NOTIFICATION_AREA_SINK_SERVICE = "com.meego.core.MNotificationAreaSink";
static const QString NOTIFICATION_AREA_SINK_PATH = "/notificationarea";

NotificationAreaSink::NotificationAreaSink()
{
    qDBusRegisterMetaType<Notification>();
    qDBusRegisterMetaType<NotificationParameters>();
    new NotificationSinkAdaptor(this);

    // Register again when the notification manager is restarted
    QDBusServiceWatcher *serviceWatcher = new QDBusServiceWatcher(NOTIFICATION_MANAGER_SERVICE, QDBusConnection::sessionBus(), QDBusServiceWatcher::WatchForOwnerChange, this);
    connect(serviceWatcher, SIGNAL(serviceRegistered(QString)), this, SLOT(registerSink()));

    QDBusConnection::sessionBus().registerService(NOTIFICATION_AREA_SINK_SERVICE);
    QDBusConnection::sessionBus().registerObject(NOTIFICATION_AREA_SINK_PATH, this);
}

NotificationAreaSink::~NotificationAreaSink()
{
    unregisterSink();

    // Destroy the remaining notifications
    foreach(MBanner *banner, notificationIdToMBanner) {
        delete banner;
    }

    // Destroy the remaining groups
    foreach(MBanner *banner, groupIdToMBanner) {
        delete banner;
    }
}

void NotificationAreaSink::registerSink()
{
    if (QDBusConnection::sessionBus().interface()->isServiceRegistered(NOTIFICATION_MANAGER_SERVICE)) {
        // The manager sends all current notifications after the registration
        clearSink();

        QDBusInterface interface(NOTIFICATION_MANAGER_SERVICE, NOTIFICATION_MANAGER_PATH, NOTIFICATION_MANAGER_INTERFACE, QDBusConnection::sessionBus());
        interface.call(QDBus::NoBlock, "registerSink", NOTIFICATION_AREA_SINK_SERVICE, NOTIFICATION_AREA_SINK_PATH);
    }
}

void NotificationAreaSink::unregisterSink()
{
    if (QDBusConnection::sessionBus().interface()->isServiceRegistered(NOTIFICATION_MANAGER_SERVICE)) {
        QDBusInterface interface(NOTIFICATION_MANAGER_SERVICE, NOTIFICATION_MANAGER_PATH, NOTIFICATION_MANAGER_INTERFACE, QDBusConnection::sessionBus());
        interface.call(QDBus::NoBlock, "unregisterSink", NOTIFICATION_AREA_SINK_SERVICE, NOTIFICATION_AREA_SINK_PATH);
    }
}

void NotificationAreaSink::clearSink()
{
    foreach(uint notificationId, notificationIdToMBanner.keys()) {
        removeNotification(notificationId);
    }
    notificationIdToMBanner.clear();

    foreach(uint groupId, groupIdToMBanner.keys()) {
        removeNotification(groupId);
        removeGroup(groupId);
    }
}

void NotificationAreaSink::setupInfoBanner(MBanner *infoBanner, const NotificationParameters &parameters)
{
    // Don't allow the scene manager to destroy the banner
    infoBanner->setManagedManually(true);

    // In the full event banners the order of the title and the subtitle needs to be reversed
    infoBanner->setTitle(infoBannerSubtitleText(parameters));
    infoBanner->setSubtitle(infoBannerTitleText(parameters));

    // Catch clicks and send signal that a banner was clicked.
    connect(infoBanner, SIGNAL(clicked()), this, SIGNAL(bannerClicked()), Qt::QueuedConnection);
    connect(infoBanner, SIGNAL(destroyed(QObject*)), this, SLOT(notificationBannerDestroyed(QObject*)));
}

void NotificationAreaSink::updateNotification(MBanner *infoBanner, const NotificationParameters &parameters)
{
    // Update the info banner widget. In the full event banners the order of the title and the subtitle needs to be reversed.
    infoBanner->setTitle(infoBannerSubtitleText(parameters));
    infoBanner->setSubtitle(infoBannerTitleText(parameters));
    updateImage(infoBanner, parameters);
    infoBanner->setProperty(USER_REMOVABLE_PROPERTY, determineUserRemovability(parameters));
    infoBanner->setBannerTimeStamp(QDateTime::fromTime_t(parameters.value("timestamp").toUInt()));
    updateActions(infoBanner, parameters);
}

void NotificationAreaSink::addGroup(uint groupId, const NotificationParameters &parameters)
{
    MBanner *infoBanner = groupIdToMBanner.value(groupId);
    if (infoBanner != NULL) {
        // If the info banner is already in the map, only update it
        updateNotification(infoBanner, parameters);
        if (notificationCountOfGroup.value(groupId) > 0) {
            emit updateNotification(*infoBanner);
        }
    } else {
        // Keep track of the mapping between IDs and info banners
        infoBanner = createInfoBanner(Notification::ApplicationEvent, groupId, parameters);
        setupInfoBanner(infoBanner, parameters);
        groupIdToMBanner.insert(groupId, infoBanner);
    }

    notificationGroupParameters[groupId] = parameters;
}

void NotificationAreaSink::removeGroup(uint groupId)
{
    removeGroupBanner(groupId);
    groupIdToMBanner.remove(groupId);
    notificationGroupParameters.remove(groupId);
}

void NotificationAreaSink::removeGroupBanner(uint groupId)
{
    if (groupIdToMBanner.contains(groupId)) {
        MBanner *infoBanner = groupIdToMBanner.value(groupId);
        if (infoBanner != NULL) {
            if (notificationCountOfGroup.value(groupId) > 0) {
                // Remove from the notification area
                emit removeNotification(*infoBanner);
            }
            groupIdToMBanner.insert(groupId, NULL);
        }
        deleteGroupFromNotificationCountOfGroup(groupId);
    }
}

void NotificationAreaSink::deleteGroupFromNotificationCountOfGroup(uint groupId)
{
    notificationCountOfGroup.remove(groupId);
    QList<uint> notificationIdList = notificationIdToGroupId.keys(groupId);
    foreach(uint notificationId, notificationIdList) {
        notificationIdToGroupId.remove(notificationId);
    }
}

void NotificationAreaSink::increaseNotificationCountOfGroup(const Notification &notification)
{
    // The notification may have been moved from another group
    if (notificationIdToGroupId.contains(notification.notificationId())) {
        decreaseNotificationCountOfGroup(notificationIdToGroupId.value(notification.notificationId()));
    }

    // Update the groupid to count of notification ids hash
    uint notificationIdCount = notificationCountOfGroup.value(notification.groupId());
    notificationCountOfGroup.insert(notification.groupId(), ++notificationIdCount);
    MBanner *infoBanner = groupIdToMBanner.value(notification.groupId());
    if (infoBanner != NULL) {
        updatePrefixForNotificationGroupBannerTimestamp(infoBanner, notificationIdCount);
    }
    // Update the notification id to group id hash
    notificationIdToGroupId.insert(notification.notificationId(), notification.groupId());
}

uint NotificationAreaSink::decreaseNotificationCountOfGroup(uint groupId)
{
    uint notificationIdsCount = notificationCountOfGroup.value(groupId);
    if (notificationIdsCount > 0) {
        notificationIdsCount--;
    }
    notificationCountOfGroup.insert(groupId, notificationIdsCount);
    MBanner *infoBanner = groupIdToMBanner.value(groupId);
    if (infoBanner != NULL) {
        updatePrefixForNotificationGroupBannerTimestamp(infoBanner, notificationCountOfGroup.value(groupId));
    }
    return notificationIdsCount;
}

MBanner *NotificationAreaSink::createGroupBanner(uint groupId, const NotificationParameters &parameters)
{
    MBanner *infoBanner = createInfoBanner(Notification::ApplicationEvent, groupId, parameters);
    setupInfoBanner(infoBanner, parameters);
    infoBanner->setParentItem(NULL);
    groupIdToMBanner.insert(groupId, infoBanner);
    return infoBanner;
}

void NotificationAreaSink::addNotificationToGroup(const Notification &notification)
{
    uint groupId = notification.groupId();

    // Does the group id exist ?
    if (groupIdToMBanner.contains(groupId)) {
        // Yes it does, so get the banner associated with this.
        MBanner *infoBanner = groupIdToMBanner.value(groupId);

        if (infoBanner == NULL) {
            // Seems like the infoBanner is NULL. So it means that the group banner was removed, but group is alive. Recreate the banner.
            infoBanner = createGroupBanner(groupId, notificationGroupParameters.value(groupId));
        }

        if (notificationCountOfGroup.value(groupId) == 0) {
            // Add the group to the notification area if this is the first notification to the group
            emit addNotification(*infoBanner);
        } else {
            emit updateNotification(*infoBanner);
        }
        increaseNotificationCountOfGroup(notification);
    }
}

void NotificationAreaSink::addStandAloneNotification(const Notification &notification)
{
    // The notification is not in a group, add it as such to notification area
    MBanner *infoBanner = notificationIdToMBanner.value(notification.notificationId());
    if (infoBanner != NULL) {
        // If the notification is already in the map, only update it
        updateNotification(infoBanner, notification.parameters());
        emit updateNotification(*infoBanner);
    } else {
        infoBanner = createInfoBanner(notification);
        setupInfoBanner(infoBanner, notification.parameters());
        notificationIdToMBanner.insert(notification.notificationId(), infoBanner);
        // Add to the notification area
        emit addNotification(*infoBanner);
    }
}

void NotificationAreaSink::addNotification(const Notification &notification)
{
    // Only application events are shown in the notification area
    if (notification.type() == Notification::ApplicationEvent) {
        if (notification.groupId() > 0) {
            addNotificationToGroup(notification);
        } else {
            addStandAloneNotification(notification);
        }
    }
}

void NotificationAreaSink::removeNotification(uint notificationId)
{
    removeStandAloneNotification(notificationId);
    removeNotificationFromGroup(notificationId);
    notificationIdToGroupId.remove(notificationId);
}

void NotificationAreaSink::removeStandAloneNotification(uint notificationId)
{
    if (notificationIdToMBanner.contains(notificationId)) {
        MBanner *infoBanner = notificationIdToMBanner.take(notificationId);

        if (infoBanner != NULL) {
            if (!notificationIdToMBanner.keys(infoBanner).isEmpty()) {
                // The info banner represents a single notification: Remove the notification ID mapping
                foreach(uint key, notificationIdToMBanner.keys(infoBanner)) {
                    notificationIdToMBanner.remove(key);
                }
            }
            // Remove from the notification area
            emit removeNotification(*infoBanner);
        }
    }
}

void NotificationAreaSink::removeNotificationFromGroup(uint notificationId)
{
    // If notifications in the banner are gone then delete the banner. Dont remove the group id.
    if (notificationIdToGroupId.contains(notificationId)) {
        uint groupId = notificationIdToGroupId.value(notificationId);
        if (decreaseNotificationCountOfGroup(groupId) == 0) {
            // removeGroupBanner() only removes the banner when the count is not zero
            notificationCountOfGroup.insert(groupId, 1);
            removeGroupBanner(groupId);
        }
    }
}

void NotificationAreaSink::notificationBannerDestroyed(QObject *obj)
{
    // Only the address is used, the banner is already gone
    MBanner *infoBanner = static_cast<MBanner *>(obj);
    QList<uint> notificationIds = notificationIdToMBanner.keys(infoBanner);
    foreach(uint notificationId, notificationIds) {
        notificationIdToMBanner.remove(notificationId);
    }

    if (notificationIds.isEmpty()) {
        QList<uint> groupIds = groupIdToMBanner.keys(infoBanner);
        foreach(uint groupId, groupIds) {
            groupIdToMBanner.insert(groupId, NULL);
            deleteGroupFromNotificationCountOfGroup(groupId);
        }
    }
}

void NotificationAreaSink::updatePrefixForNotificationGroupBannerTimestamp(MBanner *infoBanner, uint count)
{
    if (count > 1) {
        infoBanner->setPrefixTimeStamp(qtTrId("qtn_noti_timestamp_latest"));
    } else {
        infoBanner->setPrefixTimeStamp("");
    }
}
