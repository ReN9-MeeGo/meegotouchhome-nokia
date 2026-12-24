#ifndef DATESTYLE_H_
#define DATESTYLE_H_

#include <MWidgetStyle>

class DateStyle : public MWidgetStyle
{
    Q_OBJECT
    M_STYLE(DateStyle)

    M_STYLE_ATTRIBUTE(QString, dayOfWeekFormat, DayOfWeekFormat)
    M_STYLE_ATTRIBUTE(QString, dateFormat, DateFormat)
};

class DateStyleContainer : public MWidgetStyleContainer
{
    M_STYLE_CONTAINER(DateStyle)
};

#endif /* DATESTYLE_H_ */
