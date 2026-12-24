#ifndef STATUSINDICATORLABELSTYLE_H_
#define STATUSINDICATORLABELSTYLE_H_

#include <MWidgetStyle>

class StatusIndicatorLabelStyle : public MWidgetStyle
{
    Q_OBJECT
    M_STYLE(StatusIndicatorLabelStyle)

    M_STYLE_ATTRIBUTE(bool, textElide, TextElide)
    M_STYLE_ATTRIBUTE(bool, wordWrap, WordWrap)
};

class StatusIndicatorLabelStyleContainer : public MWidgetStyleContainer
{
    M_STYLE_CONTAINER(StatusIndicatorLabelStyle)
};

#endif /* STATUSINDICATORLABELSTYLE_H_ */
