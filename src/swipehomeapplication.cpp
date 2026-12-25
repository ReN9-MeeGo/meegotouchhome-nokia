/***************************************************************************
**
** Copyright (C) 2010 Nokia Corporation and/or its subsidiary(-ies).
** All rights reserved.
** Contact: Nokia Corporation (directui@nokia.com)
**
** This file is part of mhome.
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

#include "swipehomeapplication.h"
#include <MLocale>

void SwipeHomeApplication::applyPanningState(bool senderIsPanning)
{
    QObject *object = sender();
    if (object != NULL) {
        const bool wasPanning = !panningObjects.isEmpty();
        if (senderIsPanning) {
            panningObjects.insert(object);
        } else {
            panningObjects.remove(object);
        }
        const bool isPanning = !panningObjects.isEmpty();
        if (wasPanning != isPanning) {
            emit panningStateChanged(isPanning);
        }
    }
}

SwipeHomeApplication::~SwipeHomeApplication()
{
}

SwipeHomeApplication::SwipeHomeApplication(int &argc, char **argv, const QString &appIdentifier) :
    HomeApplication(argc, argv, appIdentifier)
{
    loadTranslations();
}

void SwipeHomeApplication::loadTranslations()
{
    MLocale locale;
    locale.installTrCatalog("notification");
    locale.installTrCatalog("home");
    MLocale::setDefault(locale);
}
