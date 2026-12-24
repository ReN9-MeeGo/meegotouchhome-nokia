#include "date.h"
#include <MLabel>
#include <QDateTime>
#include <QGraphicsLinearLayout>
#include <QGraphicsSceneMouseEvent>

Date::Date(QGraphicsItem *parent) :
    MStylableWidget(parent),
    locale(MLocale::createSystemMLocale()),
    pressed(false)
{
    QGraphicsLinearLayout *layout = new QGraphicsLinearLayout(Qt::Vertical);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);
    setLayout(layout);

    dayLabel = new MLabel(this);
    dayLabel->setObjectName("EventsDayLabel");
    layout->addItem(dayLabel);

    dateLabel = new MLabel(this);
    dateLabel->setObjectName("EventsDateLabel");
    layout->addItem(dateLabel);

    connect(&qmTime, SIGNAL(timeOrSettingsChanged(MeeGo::QmTime::WhatChanged)), this, SLOT(updateDate()));
    connect(locale.data(), SIGNAL(settingsChanged()), this, SLOT(updateDate()));
    locale->connectSettings();

    updateTimer.setSingleShot(true);
    connect(&updateTimer, SIGNAL(timeout()), this, SLOT(updateDate()));
    updateDate();
}

void Date::applyStyle()
{
    MStylableWidget::applyStyle();
    updateDate();
}

void Date::updateDate()
{
    QDateTime now = QDateTime::currentDateTime();

    QString dayOfWeekFormat = style()->dayOfWeekFormat();
    QString dayOfWeek = locale->formatDateTime(now, dayOfWeekFormat);
    if (!dayOfWeek.isEmpty()) {
        dayOfWeek[0] = locale->toUpper(dayOfWeek.at(0))[0];
    }
    dayLabel->setText(dayOfWeek);

    QString dateFormat = style()->dateFormat();
    if (dateFormat.isEmpty()) {
        dateLabel->setText(locale->formatDateTime(now, MLocale::DateLong, MLocale::TimeNone));
    } else {
        dateLabel->setText(locale->formatDateTime(now, dateFormat));
    }

    // Update one second after midnight
    QDateTime midnight = now.addDays(1);
    midnight.setTime(QTime());
    updateTimer.start((now.secsTo(midnight) + 1) * 1000);
}

Date::~Date()
{
}

void Date::mouseReleaseEvent(QGraphicsSceneMouseEvent *event)
{
    style().setModeDefault();
    applyStyle();

    if (pressed && rect().contains(event->pos())) {
        emit clicked();
    }
    pressed = false;
}

void Date::mouseMoveEvent(QGraphicsSceneMouseEvent *event)
{
    if (pressed) {
        if (rect().contains(event->pos())) {
            style().setModePressed();
            applyStyle();
        } else {
            style().setModeDefault();
            applyStyle();
        }
    }
}

void Date::mousePressEvent(QGraphicsSceneMouseEvent *)
{
    style().setModePressed();
    applyStyle();
    pressed = true;
}

void Date::cancelEvent(MCancelEvent *)
{
    style().setModeDefault();
    applyStyle();
    pressed = false;
}
