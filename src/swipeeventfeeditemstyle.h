#ifndef SWIPEEVENTFEEDITEMSTYLE_H_
#define SWIPEEVENTFEEDITEMSTYLE_H_

#include <MWidgetStyle>
#include <MFeedback>

class SwipeEventFeedItemStyle : public MWidgetStyle
{
    Q_OBJECT
    M_STYLE(SwipeEventFeedItemStyle)

    M_STYLE_ATTRIBUTE(int, maximumImages, MaximumImages)
    M_STYLE_ATTRIBUTE(int, maximumVideoImages, MaximumVideoImages)
    M_STYLE_ATTRIBUTE(qreal, footerOpacity, FooterOpacity)
    M_STYLE_ATTRIBUTE(QString, footerSeparator, FooterSeparator)
    M_STYLE_PTR_ATTRIBUTE(QPixmap *, videoOverlayImage, VideoOverlayImage)
    M_STYLE_ATTRIBUTE(QSize, videoOverlaySize, VideoOverlaySize)
    M_STYLE_ATTRIBUTE(qreal, videoOverlayOpacity, VideoOverlayOpacity)
    M_STYLE_PTR_ATTRIBUTE(QPixmap *, iconMaskImage, IconMaskImage)
    M_STYLE_ATTRIBUTE(MFeedback, clearRelatedItemsFeedback, ClearRelatedItemsFeedback)
};

class SwipeEventFeedItemStyleContainer : public MWidgetStyleContainer
{
    M_STYLE_CONTAINER(SwipeEventFeedItemStyle)
    M_STYLE_MODE(Pressed)
};

#endif /* SWIPEEVENTFEEDITEMSTYLE_H_ */
