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

#include "notificationareaview.h"
#include "notificationarea.h"
#include "notificationarealayoutanimation.h"
#include "widgetnotificationsink.h"
#include <MViewCreator>
#include <MStylableWidget>
#include <MBanner>
#include <MButton>
#include <MLabel>
#include <MLayout>
#include <MLinearLayoutPolicy>
#include <MSeparator>
#include <QGraphicsLinearLayout>
#include <QTimer>

NotificationAreaView::NotificationAreaView(NotificationArea *controller) :
    MWidgetView(controller),
    controller(controller),
    bannerPolicy(NULL),
    clearButton(NULL),
    header(new MLabel),
    headerContainer(new MStylableWidget),
    clearedBanners(0),
    layout(new MLayout)
{
    this->controller->setStyleName("Hidden");
    this->controller->setVisible(false);

    NotificationAreaLayoutAnimation *animation = new NotificationAreaLayoutAnimation(layout, controller);
    animation->setObjectName("NotificationAreaLayoutAnimation");

    // Set up the main layout
    MLayout *mainLayout = new MLayout;
    MLinearLayoutPolicy *mainPolicy = new MLinearLayoutPolicy(mainLayout, Qt::Vertical);
    mainPolicy->setStyleName("NotificationAreaMainLayoutPolicy");
    mainPolicy->setContentsMargins(0, 0, 0, 0);
    mainPolicy->setSpacing(0);

    // Set up the header
    QGraphicsLinearLayout *containerLayout = new QGraphicsLinearLayout(Qt::Vertical);
    containerLayout->setContentsMargins(0, 0, 0, 0);
    containerLayout->setSpacing(0);
    MSeparator *separator = new MSeparator;
    separator->setStyleName("CommonItemDividerInverted");
    QGraphicsLinearLayout *headerLayout = new QGraphicsLinearLayout(Qt::Horizontal);
    headerLayout->setContentsMargins(0, 0, 0, 0);
    headerLayout->setSpacing(0);
    header->setStyleName("EventsViewHeaderLabel");
    headerLayout->addItem(header);

    // Put a clear button into the header layout
    clearButton = new MButton;
    clearButton->setObjectName("ClearButton");
    clearButton->setStyleName("NotificationAreaClearButtonHidden");
    connect(clearButton, SIGNAL(clicked()), controller, SLOT(removeAllRemovableBanners()));
    headerLayout->addStretch();
    headerLayout->addItem(clearButton);
    containerLayout->addItem(separator);
    containerLayout->addItem(headerLayout);
    headerContainer->setLayout(containerLayout);

    mainPolicy->addItem(layout);
    mainLayout->setContentsMargins(0, 0, 0, 0);
    mainLayout->setPolicy(mainPolicy);
    controller->setLayout(mainLayout);

    retranslateView();
    connect(controller, SIGNAL(retranslateUiRequested()), this, SLOT(retranslateView()));

    clearAllTimeLine.setCurveShape(QTimeLine::LinearCurve);
    connect(&clearAllTimeLine, SIGNAL(frameChanged(int)), this, SLOT(clearAllAnimationFrame(int)));
    connect(this, SIGNAL(clearedAll()), this->controller, SLOT(requestRemovableBannersRemoval()));
}

NotificationAreaView::~NotificationAreaView()
{
    delete headerContainer;
}

void NotificationAreaView::updateBannerLayoutPolicy()
{
    MLinearLayoutPolicy *policy = new MLinearLayoutPolicy(layout, Qt::Vertical);
    policy->setStyleName("NotificationAreaBannerLayoutPolicy");
    policy->setContentsMargins(0, 0, 0, 0);
    policy->setSpacing(0);

    updateClearButton();
    updateNotificationAreaVisibility();

    policy->insertItem(0, headerContainer);
    for (int i = 0; i < model()->banners().count(); i++) {
        policy->insertItem(i + 1, model()->banners().at(i));
    }
    policy->addStretch();
    layout->setPolicy(policy);

    delete bannerPolicy;
    bannerPolicy = policy;
}

void NotificationAreaView::updateNotificationAreaVisibility()
{
    disconnect(layout->animation(), SIGNAL(finished()), this, SLOT(updateNotificationAreaVisibility()));

    const bool visible = !model()->banners().isEmpty();
    controller->setStyleName(visible ? "" : "Hidden");
    controller->setVisible(visible);
}

void NotificationAreaView::retranslateView()
{
    //% "Clear"
    clearButton->setText(qtTrId("qtn_noti_clear"));
    header->setText(qtTrId("qtn_noti_title"));
}

void NotificationAreaView::updateData(const QList<const char *>& modifications)
{
    MWidgetView::updateData(modifications);

    const char *member;
    foreach(member, modifications) {
        if (member == NotificationAreaModel::Banners) {
            if (model()->bannersBeingRemoved().isEmpty()) {
                // The first item of the policy is the header
                if (bannerPolicy != NULL && bannerPolicy->count() - 1 > model()->banners().count()) {
                    bannerPolicy->activate();
                    for (int i = 1; i < bannerPolicy->count(); i++) {
                        MBanner *banner = static_cast<MBanner *>(bannerPolicy->itemAt(i));
                        if (!model()->banners().contains(banner)) {
                            bannerPolicy->removeItem(banner);
                            layout->removeItem(banner);
                            removeHeaderIfEmpty();
                        }
                    }
                } else {
                    QTimer::singleShot(style()->updateLayoutPolicyDelay(), this, SLOT(updateBannerLayoutPolicy()));
                }
            }
        } else if (member == NotificationAreaModel::BannersBeingRemoved) {
            if (model()->bannersBeingRemoved().count() > 0) {
                startClearAllAnimation();
            }
        }
    }
}

void NotificationAreaView::clearAllAnimationFrame(int frame)
{
    for (int i = frame; i < clearedBanners; i++) {
        bannerPolicy->removeItem(model()->bannersBeingRemoved().at(i));
    }
    clearedBanners = frame;

    if (frame == 0) {
        removeHeaderIfEmpty();
        emit clearedAll();
        updateData(QList<const char *>() << NotificationAreaModel::Banners);
    }
}

void NotificationAreaView::removeHeaderIfEmpty()
{
    updateClearButton();
    if (model()->banners().isEmpty()) {
        if (bannerPolicy->itemAt(0) == headerContainer) {
            bannerPolicy->removeItem(headerContainer);
            connect(layout->animation(), SIGNAL(finished()), this, SLOT(updateNotificationAreaVisibility()));
        }
    }
}

void NotificationAreaView::updateClearButton()
{
    bool removableBannersExist = false;
    foreach(MBanner *banner, model()->banners()) {
        removableBannersExist |= banner->property(WidgetNotificationSink::USER_REMOVABLE_PROPERTY).toBool();
    }
    clearButton->setStyleName(removableBannersExist ? "NotificationAreaClearButton" : "NotificationAreaClearButtonHidden");
}

void NotificationAreaView::applyStyle()
{
    MWidgetView::applyStyle();
}

void NotificationAreaView::startClearAllAnimation()
{
    clearedBanners = model()->bannersBeingRemoved().count();
    clearAllTimeLine.setDuration(style()->clearAllAnimationDuration());
    clearAllTimeLine.setStartFrame(clearedBanners);
    clearAllTimeLine.setEndFrame(0);
    clearAllTimeLine.setUpdateInterval(style()->clearAllAnimationDuration() / clearedBanners);
    clearAllTimeLine.start();
}

M_REGISTER_VIEW_NEW(NotificationAreaView, NotificationArea)
