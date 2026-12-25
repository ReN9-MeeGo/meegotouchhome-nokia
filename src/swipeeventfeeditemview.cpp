#include "swipeeventfeeditemview.h"
#include <MApplication>
#include <MImageWidget>
#include <MLabel>
#include <MLocale>
#include <MTheme>
#include <MViewCreator>
#include <QGraphicsLinearLayout>
#include <QPainter>
#include <QRegExp>
#include "swipeeventfeeditem.h"

void SwipeEventFeedItemView::updateData(const QList<const char *> &modifications)
{
    MWidgetView::updateData(modifications);

    foreach (const char *member, modifications) {
        if (member == SwipeEventFeedItemModel::Icon) {
            setImage(icon, model()->icon(), true);
        } else if (member == SwipeEventFeedItemModel::Title) {
            title->setText(model()->title());
            title->setStyleName(!model()->title().isEmpty() ? "EventFeedItemTitleLabel" : "EventFeedItemEmptyLabel");
        } else if (member == SwipeEventFeedItemModel::Body) {
            body->setText(QString(model()->body()).remove(QRegExp("(<br/>)*$")));
            body->setStyleName(!model()->body().isEmpty() ? "EventFeedItemBodyLabel" : "EventFeedItemEmptyLabel");
        } else if (member == SwipeEventFeedItemModel::Timestamp) {
            formatTimestamp();
            timestamp->setStyleName(model()->timestamp() != QDateTime() ? "EventFeedItemTimestampLabel" : "EventFeedItemEmptyLabel");
            timestamp->setProperty("timestamp", model()->timestamp().toString(Qt::ISODate));
            startTimestampTimer();
        } else if (member == SwipeEventFeedItemModel::Footer) {
            footer->setText(model()->footer());
            footer->setStyleName(!model()->footer().isEmpty() ? "EventFeedItemFooterLabel" : "EventFeedItemEmptyLabel");
        } else if (member == SwipeEventFeedItemModel::ImageList) {
            foreach (SwipeEventFeedItemModel::ImageItem image, model()->imageList()) {
                if (image.second == "video") {
                    video = true;
                    break;
                }
            }
            updateImages();
        }

        // The separator is only needed between a timestamp and a footer
        separator->setStyleName(model()->footer().isEmpty() || model()->timestamp() == QDateTime() ?
                                "EventFeedItemEmptyLabel" : "EventFeedItemFooterSeparatorLabel");
    }
}

void SwipeEventFeedItemView::applyStyle()
{
    MWidgetView::applyStyle();

    if (model()->imageList().count() > style()->maximumImages()) {
        updateImages();
    }

    separator->setText(style()->footerSeparator());
    timestamp->setOpacity(style()->footerOpacity());
    separator->setOpacity(style()->footerOpacity());
    footer->setOpacity(style()->footerOpacity());

    const MImageWidgetStyle *iconStyle = static_cast<const MImageWidgetStyle *>(MTheme::style("MImageWidgetStyle", "EventFeedIcon"));
    const MImageWidgetStyle *videoStyle = static_cast<const MImageWidgetStyle *>(MTheme::style("MImageWidgetStyle", "EventFeedImageVideo"));
    iconSize = iconStyle->preferredSize();
    videoImageSize = videoStyle->preferredSize();
    MTheme::releaseStyle(iconStyle);
    MTheme::releaseStyle(videoStyle);
}

void SwipeEventFeedItemView::updateImages()
{
    clearImages();

    if (!model()->imageList().isEmpty()) {
        int count = qMin(model()->imageList().count(), maximumImages());
        QString styleName = video ? "EventFeedImageVideo" : count <= 2 ? "EventFeedImageLarge" : "EventFeedImageSmall";
        for (int i = 0; i < count; i++) {
            MImageWidget *image = new MImageWidget;
            image->setStyleName(styleName);
            image->setView(new HQImageWidgetView(image));
            image->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
            setImage(image, model()->imageList().at(i).first, false);
            imagesLayout->addItem(image);
        }
        controller->layout()->activate();
    }
}

void SwipeEventFeedItemView::setImage(MImageWidget *widget, const QString &image, bool isIcon)
{
    QPixmap pixmap;
    if (widget) {
        if (image.startsWith('/')) {
            pixmap.load(image);
            widget->setPixmap(pixmap);
        } else {
            widget->setImage(image);
        }

        if (isIcon && style()->iconMaskImage()) {
            pixmap = QPixmap(iconSize);
            pixmap.fill(Qt::transparent);
            QPainter painter;
            painter.begin(&pixmap);
            painter.setRenderHint(QPainter::SmoothPixmapTransform);
            painter.setCompositionMode(QPainter::CompositionMode_Source);
            QSize size = widget->pixmap()->size();
            size.scale(pixmap.size(), Qt::KeepAspectRatio);
            painter.drawPixmap(QRect((pixmap.width() - size.width()) / 2, (pixmap.height() - size.height()) / 2,
                                     size.width(), size.height()), *widget->pixmap());
            painter.setCompositionMode(QPainter::CompositionMode_DestinationIn);
            painter.drawPixmap(QRect(QPoint(), pixmap.size()), *style()->iconMaskImage());
            painter.end();
            widget->setPixmap(pixmap);
        }

        if (video && !isIcon && style()->videoOverlayImage()) {
            QPainter painter;
            pixmap = *widget->pixmap();
            QPixmap scaled = pixmap.scaled(videoImageSize, Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
            painter.begin(&scaled);
            painter.setRenderHint(QPainter::SmoothPixmapTransform);
            painter.setOpacity(style()->videoOverlayOpacity());
            QSize size = style()->videoOverlaySize();
            painter.drawPixmap(QRect((scaled.width() - size.width()) / 2, (scaled.height() - size.height()) / 2,
                                     size.width(), size.height()), *style()->videoOverlayImage());
            painter.end();
            widget->setPixmap(scaled);
        }
    }
}

void SwipeEventFeedItemView::handleTimeChange(MeeGo::QmTime::WhatChanged)
{
    formatTimestamp();
    startTimestampTimer();
}

void SwipeEventFeedItemView::formatTimestamp()
{
    QString text;
    if (model()->timestamp().daysTo(QDateTime::currentDateTime()) > 0) {
        text = MLocale().formatDateTime(model()->timestamp().toLocalTime(), MLocale::DateShort, MLocale::TimeNone) + " | " +
               MLocale().formatDateTime(model()->timestamp().toLocalTime(), MLocale::DateNone, MLocale::TimeShort);
    } else {
        text = MLocale().formatDateTime(model()->timestamp().toLocalTime(), MLocale::DateNone, MLocale::TimeShort);
    }
    timestamp->setText(text);
}

SwipeEventFeedItemView::SwipeEventFeedItemView(SwipeEventFeedItem *controller) :
    MWidgetView(controller),
    controller(controller),
    pressed(false),
    icon(new MImageWidget),
    title(new MLabel),
    body(new MLabel),
    timestamp(new MLabel),
    footer(new MLabel),
    separator(new MLabel),
    imagesLayout(NULL),
    video(false)
{
    icon->setStyleName("EventFeedIcon");
    icon->setView(new HQImageWidgetView(icon));
    icon->setZoomFactor(1.0f);

    title->setTextElide(true);
    body->setWordWrap(true);
    body->setTextElide(true);
    body->setTextFormat(Qt::RichText);
    footer->setTextElide(true);
    separator->setTextFormat(Qt::RichText);

    this->controller->setLayout(createMainLayout());

    connect(this, SIGNAL(clicked()), this->controller, SIGNAL(clicked()));
    connect(MApplication::instance(), SIGNAL(localeSettingsChanged()), this, SLOT(formatTimestamp()));
    connect(&timestampTimer, SIGNAL(timeout()), this, SLOT(formatTimestamp()));
    connect(&qmTime, SIGNAL(timeOrSettingsChanged(MeeGo::QmTime::WhatChanged)),
            this, SLOT(handleTimeChange(MeeGo::QmTime::WhatChanged)));
    connect(this->controller, SIGNAL(clearRelatedItemsRequested(SwipeEventFeedItem *)), this, SLOT(playClearRelatedItemsFeedback()));
}

void SwipeEventFeedItemView::setupModel()
{
    MWidgetView::setupModel();

    updateData(QList<const char *>() << SwipeEventFeedItemModel::Icon
                                     << SwipeEventFeedItemModel::Title
                                     << SwipeEventFeedItemModel::Body
                                     << SwipeEventFeedItemModel::Timestamp
                                     << SwipeEventFeedItemModel::Footer
                                     << SwipeEventFeedItemModel::ImageList);
}

void HQImageWidgetView::drawContents(QPainter *painter, const QStyleOptionGraphicsItem *option) const
{
    painter->setRenderHint(QPainter::SmoothPixmapTransform);
    MImageWidgetView::drawContents(painter, option);
}

SwipeEventFeedItemView::~SwipeEventFeedItemView()
{
}

QGraphicsLinearLayout *SwipeEventFeedItemView::createMainLayout()
{
    QGraphicsLinearLayout *layout = new QGraphicsLinearLayout(Qt::Horizontal);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);
    layout->addItem(createIconLayout());
    layout->addItem(createContentLayout());
    return layout;
}

QGraphicsLinearLayout *SwipeEventFeedItemView::createIconLayout()
{
    QGraphicsLinearLayout *layout = new QGraphicsLinearLayout(Qt::Vertical);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);
    layout->addItem(icon);
    layout->addStretch();
    return layout;
}

QGraphicsLinearLayout *SwipeEventFeedItemView::createContentLayout()
{
    QGraphicsLinearLayout *layout = new QGraphicsLinearLayout(Qt::Vertical);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);
    layout->addItem(title);
    layout->addStretch();
    layout->addItem(body);
    layout->addItem(createImagesLayout());
    layout->addItem(createFooterLayout());
    layout->addStretch();
    return layout;
}

QGraphicsLinearLayout *SwipeEventFeedItemView::createFooterLayout()
{
    QGraphicsLinearLayout *layout = new QGraphicsLinearLayout(Qt::Horizontal);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);
    layout->addItem(timestamp);
    layout->addItem(separator);
    layout->addItem(footer);
    layout->addStretch();
    return layout;
}

QGraphicsLinearLayout *SwipeEventFeedItemView::createImagesLayout()
{
    imagesLayout = new QGraphicsLinearLayout(Qt::Horizontal);
    imagesLayout->setContentsMargins(0, 0, 0, 0);
    imagesLayout->setSpacing(0);
    return imagesLayout;
}

int SwipeEventFeedItemView::maximumImages() const
{
    return video ? style()->maximumVideoImages() : style()->maximumImages();
}

void SwipeEventFeedItemView::mousePressEvent(QGraphicsSceneMouseEvent *)
{
    style().setModePressed();
    applyStyle();
    pressed = true;
}

void SwipeEventFeedItemView::mouseReleaseEvent(QGraphicsSceneMouseEvent *)
{
    style().setModeDefault();
    applyStyle();
    if (pressed) {
        emit clicked();
    }
    pressed = false;
}

void SwipeEventFeedItemView::cancelEvent(MCancelEvent *)
{
    style().setModeDefault();
    applyStyle();
    pressed = false;
}

void SwipeEventFeedItemView::startTimestampTimer()
{
    // The timestamp format changes at midnight after the event
    int msecsLeft = QDateTime::currentDateTime().msecsTo(QDateTime(model()->timestamp().date().addDays(1)));
    timestampTimer.stop();
    if (msecsLeft >= 0) {
        timestampTimer.setSingleShot(true);
        timestampTimer.start(msecsLeft);
    }
}

void SwipeEventFeedItemView::playClearRelatedItemsFeedback()
{
    style()->clearRelatedItemsFeedback().play();
}

M_REGISTER_VIEW_NEW(SwipeEventFeedItemView, SwipeEventFeedItem)

void SwipeEventFeedItemView::clearImages()
{
    while (imagesLayout->count() > 0) {
        QGraphicsLayoutItem *item = imagesLayout->itemAt(0);
        imagesLayout->removeAt(0);
        delete item;
    }
}
