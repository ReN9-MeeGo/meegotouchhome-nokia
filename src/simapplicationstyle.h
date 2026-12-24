#ifndef SIMAPPLICATIONSTYLE_H_
#define SIMAPPLICATIONSTYLE_H_

#include <MWidgetStyle>

class SIMApplicationStyle : public MWidgetStyle
{
    Q_OBJECT
    M_STYLE(SIMApplicationStyle)

    M_STYLE_ATTRIBUTE(QString, iconId, IconId)
    M_STYLE_ATTRIBUTE(QSize, iconSize, IconSize)
};

class SIMApplicationStyleContainer : public MWidgetStyleContainer
{
    M_STYLE_CONTAINER(SIMApplicationStyle)
};

#endif /* SIMAPPLICATIONSTYLE_H_ */
