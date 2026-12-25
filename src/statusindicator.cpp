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

#include "statusindicator.h"
#include "contextframeworkcontext.h"
#include "contextitem.h"

StatusIndicator::StatusIndicator(QGraphicsItem *parent) :
    MWidgetController(new StatusIndicatorModel, parent)
{
}

StatusIndicator::~StatusIndicator()
{
    foreach(ContextItem* item, contextItems) {
        delete item;
    }
}

void StatusIndicator::updateGeometry()
{
    MWidgetController::updateGeometry();
}

void StatusIndicator::setStyleNameAndUpdate(const QString &name)
{
    setStyleName(name);
    update();
}

void StatusIndicator::setValue(QVariant value)
{
    model()->setValue(value);
}

QVariant StatusIndicator::value() const
{
    return model()->value();
}

ContextItem *StatusIndicator::createContextItem(ApplicationContext &context, const QString &key)
{
    ContextItem *item = context.createContextItem(key);
    item->subscribe();
    contextItems.append(item);
    return item;
}

SIMApplicationNameStatusIndicator::SIMApplicationNameStatusIndicator(ApplicationContext &context, QGraphicsItem *parent) :
    StatusIndicator(parent)
{
    setStyleName(metaObject()->className());
    menuTitle = createContextItem(context, "/com/nokia/simatkui/applicationtitle");
    connect(menuTitle, SIGNAL(contentsChanged()), this, SLOT(menuTitleChanged()));
    menuTitleChanged();
}

SIMApplicationNameStatusIndicator::~SIMApplicationNameStatusIndicator()
{
}

void SIMApplicationNameStatusIndicator::menuTitleChanged()
{
    QString title = menuTitle->value().toString();
    setValue(title.isEmpty() ? qtTrId("qtn_comm_appname_simtoolkit") : title);
}

CellNameStatusIndicator::CellNameStatusIndicator(ApplicationContext &context, QGraphicsItem *parent) :
    StatusIndicator(parent)
{
    cellName = createContextItem(context, "Cellular.CellName");
    cellNameEnabled = createContextItem(context, "Cellular.CellNameDisplayEnabled");
    connect(cellName, SIGNAL(contentsChanged()), this, SLOT(cellNameChanged()));
    connect(cellNameEnabled, SIGNAL(contentsChanged()), this, SLOT(cellNameChanged()));
    cellNameChanged();
}

CellNameStatusIndicator::~CellNameStatusIndicator()
{
}

bool CellNameStatusIndicator::hasValue() const
{
    return cellNameEnabled->value().toBool() && !cellName->value().toString().isEmpty();
}

void CellNameStatusIndicator::cellNameChanged()
{
    QString name = cellNameEnabled->value().toBool() ? cellName->value().toString() : QString();
    setValue(name.isEmpty() ? QString() : qtTrId("qtn_home_events_sim_cell_id") + ' ' + name);
    setStyleName(value().toString().isEmpty() ? QString(metaObject()->className()) + "Hidden" : metaObject()->className());
    emit valueChanged();
}

IdleTextStatusIndicator::IdleTextStatusIndicator(ApplicationContext &context, QGraphicsItem *parent) :
    StatusIndicator(parent)
{
    idleText = createContextItem(context, "/com/nokia/simatkui/idletext");
    connect(idleText, SIGNAL(contentsChanged()), this, SLOT(idleTextChanged()));
    idleTextChanged();
}

IdleTextStatusIndicator::~IdleTextStatusIndicator()
{
}

bool IdleTextStatusIndicator::hasValue() const
{
    return !idleText->value().toString().isEmpty();
}

void IdleTextStatusIndicator::idleTextChanged()
{
    setValue(idleText->value());
    setStyleName(value().toString().isEmpty() ? QString(metaObject()->className()) + "Hidden" : metaObject()->className());
    emit valueChanged();
}
