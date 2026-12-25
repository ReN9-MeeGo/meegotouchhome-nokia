#include "swipelauncherbuttonview.h"
#include "swipelauncherbutton.h"
#include "swipeclosebutton.h"
#include "imageblur.h"
#include "mainwindow.h"
#include <MCancelEvent>
#include <MLabel>
#include <MSceneManager>
#include <MViewCreator>
#include <QCoreApplication>
#include <QGraphicsScale>
#include <QPainter>
#include <QParallelAnimationGroup>
#include <QPropertyAnimation>

static const char *const CLOSE_ANIMATION_PROPERTY = "closeAnimation";
static const char *const ORIGINAL_VISIBILITY_PROPERTY = "originalVisibility";

SwipeLauncherButtonView::SwipeLauncherButtonView(SwipeLauncherButton *controller) :
    LauncherButtonView(controller),
    controller(controller),
    scale(new QGraphicsScale(this->controller)),
    opacityAnimation(new QPropertyAnimation(controller, "opacity", this)),
    zoomAnimation(new QPropertyAnimation(this, "zoom", this)),
    animationGroup(new QParallelAnimationGroup(this)),
    closeButton(NULL),
    dropShadowRadius(0),
    dropShadowVisible(false),
    editMode(SwipeLauncherButtonModel::EditModeDisabled),
    animationsEnabled(true)
{
    animationGroup->addAnimation(zoomAnimation);
    animationGroup->addAnimation(opacityAnimation);
    connect(animationGroup, SIGNAL(finished()), this, SLOT(informStateAnimated()));
    connect(this, SIGNAL(closed()), controller, SIGNAL(closed()));

    QList<QGraphicsTransform *> transformations;
    transformations.append(scale);
    this->controller->setTransformations(transformations);

    connect(MainWindow::instance()->sceneManager(), SIGNAL(orientationAboutToChange(M::Orientation)), this, SLOT(disableCache()));
    connect(MainWindow::instance()->sceneManager(), SIGNAL(orientationChangeFinished(M::Orientation)), this, SLOT(enableCache()));

    this->controller->setFlag(QGraphicsItem::ItemIgnoresParentOpacity);
    enableCache();
}

void SwipeLauncherButtonView::updateData(const QList<const char *> &modifications)
{
    LauncherButtonView::updateData(modifications);

    const char *member;
    foreach (member, modifications) {
        if (member == SwipeLauncherButtonModel::EditMode) {
            if (model()->buttonState() == LauncherButtonModel::Downloading || model()->buttonState() == LauncherButtonModel::Installing) {
                controller->setEnabled(model()->editMode() != SwipeLauncherButtonModel::EditModeDisabled);
            }
            editModeChanged(editMode, model()->editMode());
            editMode = model()->editMode();
            updateCloseButtonActivity();
        } else if (member == SwipeLauncherButtonModel::VisualMode) {
            updateStyleMode();
            updateCloseButtonActivity();
        } else if (member == SwipeLauncherButtonModel::Removable) {
            updateCloseButton();
        } else if (member == LauncherButtonModel::ButtonState) {
            if (model()->buttonState() == LauncherButtonModel::Closing) {
                startCloseAnimation();
            } else {
                cancelCloseAnimation();
            }
        } else if (isCached() && member != LauncherButtonModel::OperationProgress) {
            cacheContents();
        }
    }
}

void SwipeLauncherButtonView::editModeChanged(SwipeLauncherButtonModel::EditModeState oldMode, SwipeLauncherButtonModel::EditModeState newMode)
{
    if (oldMode == SwipeLauncherButtonModel::EditModeBeingDragged) {
        setDropShadowVisible(false);
    }
    if (newMode == SwipeLauncherButtonModel::EditModeBeingDragged) {
        setDropShadowVisible(true);
    }
    updateStyleMode();
}

void SwipeLauncherButtonView::updateStyleMode()
{
    switch (model()->visualMode()) {
    case SwipeLauncherButtonModel::Normal:
    switch (model()->editMode()) {
    case SwipeLauncherButtonModel::EditModeDisabled:
        style().setModeDefault();
        break;
    case SwipeLauncherButtonModel::EditModeEnabled:
        style().setModeEditModeEnabled();
        break;
    case SwipeLauncherButtonModel::EditModeReorder:
        style().setModeEditModeReorder();
        break;
    case SwipeLauncherButtonModel::EditModeBeingDragged:
        style().setModeEditModeBeingDragged();
        break;
    case SwipeLauncherButtonModel::EditModeDroppedToFolder:
        style().setModeEditModeDroppedToFolder();
        break;
    }
        break;
    case SwipeLauncherButtonModel::Background:
        if (model()->editMode() == SwipeLauncherButtonModel::EditModeDisabled) {
            style().setModeBackground();
        } else {
            style().setModeBackgroundEditMode();
        }
        break;
    case SwipeLauncherButtonModel::OpenFolder:
        if (model()->editMode() == SwipeLauncherButtonModel::EditModeDisabled) {
            style().setModeOpenFolder();
        } else {
            style().setModeOpenFolderEditMode();
        }
        break;
    case SwipeLauncherButtonModel::ActiveFolder:
        style().setModeActiveFolder();
        break;
    }

    if (style().currentMode() != styleMode) {
        startStyleAnimation();
        styleMode = style().currentMode();
    }
}

void SwipeLauncherButtonView::setupModel()
{
    LauncherButtonView::setupModel();

    animationsEnabled = false;
    updateData(QList<const char *>() << SwipeLauncherButtonModel::EditMode << SwipeLauncherButtonModel::Removable);
    animationsEnabled = true;
}

void SwipeLauncherButtonView::updateCloseButton()
{
    delete closeButton;
    closeButton = NULL;
    controller->setLayout(NULL);

    if (model()->removable()) {
        closeButton = new SwipeCloseButton(controller);
        closeButton->setStyleName("LauncherButtonCloseButton");
        connect(closeButton, SIGNAL(clicked()), controller, SLOT(uninstall()));
        updateCloseButtonActivity();
        closeButton->setPos(style()->closeButtonPosition());
    }
}

SwipeLauncherButtonView::~SwipeLauncherButtonView()
{
}

void SwipeLauncherButtonView::startStyleAnimation()
{
    animationGroup->stop();

    qreal currentZoom = zoom();
    qreal currentOpacity = controller->opacity();
    if (animationsEnabled) {
        zoomAnimation->setStartValue(currentZoom);
        opacityAnimation->setStartValue(currentOpacity);
        opacityAnimation->setEndValue(style()->opacity());
        opacityAnimation->setDuration(style()->opacityDuration());
        opacityAnimation->setEasingCurve(style()->opacityEasingCurve());
        zoomAnimation->setEndValue(style()->zoom());
        zoomAnimation->setDuration(style()->zoomDuration());
        zoomAnimation->setEasingCurve(style()->zoomEasingCurve());
        // Without effect in the original too: easingCurve() returns a copy
        zoomAnimation->easingCurve().setOvershoot(style()->zoomOvershoot());
        animationGroup->setProperty(CLOSE_ANIMATION_PROPERTY, false);
        animationGroup->start();
    } else {
        setZoom(style()->zoom());
        controller->setOpacity(style()->opacity());
    }

    if (!style()->styleModeFeedback().name().isNull()) {
        style()->styleModeFeedback().play();
    }
}

void SwipeLauncherButtonView::cancelEvent(MCancelEvent *event)
{
    if (closeButton != NULL) {
        MCancelEvent cancelEvent;
        QCoreApplication::sendEvent(closeButton, &cancelEvent);
    }
    LauncherButtonView::cancelEvent(event);
}

void SwipeLauncherButtonView::applyStyle()
{
    LauncherButtonView::applyStyle();

    dropShadowRadius = style()->dropShadowRadius();
    if (isCached()) {
        cacheContents();
    }
    if (closeButton != NULL) {
        closeButton->setPos(style()->closeButtonPosition());
    }
}

void SwipeLauncherButtonView::setDropShadowVisible(bool visible)
{
    if (visible) {
        model()->setDown(false);
    }
    dropShadowVisible = visible;
    cacheContents();
}

void SwipeLauncherButtonView::updateCloseButtonActivity()
{
    if (closeButton != NULL) {
        if (model()->editMode() == SwipeLauncherButtonModel::EditModeEnabled && model()->visualMode() == SwipeLauncherButtonModel::Normal) {
            closeButton->setActive(true);
        } else {
            closeButton->setActive(false);
        }
    }
}

void SwipeLauncherButtonView::startCloseAnimation()
{
    animationGroup->stop();
    if (controller->isOnDisplay()) {
        style()->closeFeedback().play();
    }

    zoomAnimation->setStartValue(zoom());
    zoomAnimation->setEndValue(style()->closeAnimationZoom());
    zoomAnimation->setEasingCurve(style()->closeAnimationEasingCurve());
    zoomAnimation->setDuration(style()->closeAnimationDuration());
    opacityAnimation->setStartValue(controller->opacity());
    opacityAnimation->setEndValue(0);
    opacityAnimation->setEasingCurve(style()->closeAnimationEasingCurve());
    opacityAnimation->setDuration(style()->closeAnimationDuration());
    animationGroup->setProperty(CLOSE_ANIMATION_PROPERTY, true);
    animationGroup->start();
}

void SwipeLauncherButtonView::informStateAnimated()
{
    if (model()->buttonState() == LauncherButtonModel::Closing) {
        emit closed();
    }
}

qreal SwipeLauncherButtonView::zoom() const
{
    return scale->xScale();
}

void SwipeLauncherButtonView::cancelCloseAnimation()
{
    if (animationGroup->state() == QAbstractAnimation::Running && animationGroup->property(CLOSE_ANIMATION_PROPERTY) == true) {
        animationGroup->stop();
        setZoom(zoomAnimation->startValue().toReal());
        controller->setOpacity(opacityAnimation->startValue().toReal());
    }
}

void SwipeLauncherButtonView::setZoom(qreal zoom)
{
    scale->setXScale(zoom);
    scale->setYScale(zoom);
}

void SwipeLauncherButtonView::setGeometry(const QRectF &rect)
{
    LauncherButtonView::setGeometry(rect);
    scale->setOrigin(QVector3D(rect.center() - rect.topLeft()));
}

QRectF SwipeLauncherButtonView::boundingRect() const
{
    QRectF rect = LauncherButtonView::boundingRect();
    if (dropShadowVisible) {
        rect.adjust(-dropShadowRadius, -dropShadowRadius, dropShadowRadius, dropShadowRadius);
    }
    return rect;
}

void SwipeLauncherButtonView::paint(QPainter *painter, const QStyleOptionGraphicsItem *option, QWidget *widget)
{
    if (cacheEnabled) {
        if (cache.isNull()) {
            cacheContents();
        }
        painter->save();
        painter->setOpacity(controller->effectiveOpacity() * style()->contentOpacity());
        painter->setRenderHint(QPainter::SmoothPixmapTransform);
        painter->drawPixmap(cacheOffset, cache);
        painter->restore();
    } else {
        LauncherButtonView::paint(painter, option, widget);
    }
}

void SwipeLauncherButtonView::cacheContents()
{
    clearCache();

    QRectF rect = boundingRect();
    cacheOffset = rect.topLeft();
    QPixmap pixmap(rect.width(), rect.height());
    pixmap.fill(Qt::transparent);
    QPainter painter(&pixmap);
    if (painter.isActive()) {
        qreal opacity = controller->opacity();
        controller->setOpacity(1);
        if (dropShadowVisible) {
            drawDropShadow(&painter);
        }
        painter.translate(-cacheOffset);
        LauncherButtonView::paint(&painter, NULL, NULL);

        MLabel *label = controller->label();
        if (label != NULL) {
            QVariant originalVisibility = label->property(ORIGINAL_VISIBILITY_PROPERTY);
            label->setVisible(originalVisibility.isValid() ? originalVisibility.toBool() : true);
            painter.translate(label->pos());
            label->paint(&painter, NULL, NULL);
            painter.translate(-label->pos());
            label->setVisible(false);
        }

        cache = pixmap;
        controller->setOpacity(opacity);
    }
}

void SwipeLauncherButtonView::drawDropShadow(QPainter *painter)
{
    QImage image(boundingRect().toAlignedRect().size(), QImage::Format_ARGB32);
    image.fill(0);
    QPainter imagePainter(&image);
    imagePainter.translate(-boundingRect().topLeft());
    LauncherButtonView::paint(&imagePainter, NULL, NULL);

    painter->save();
    painter->setOpacity(style()->dropShadowOpacity());
    painter->drawImage(-dropShadowRadius, -dropShadowRadius, createShadow(image, dropShadowRadius, style()->dropShadowColor()));
    painter->restore();
}

void SwipeLauncherButtonView::enableCache()
{
    cacheEnabled = true;
    MLabel *label = controller->label();
    if (label != NULL) {
        label->setProperty(ORIGINAL_VISIBILITY_PROPERTY, label->isVisible());
    }
    clearCache();
}

void SwipeLauncherButtonView::disableCache()
{
    cacheEnabled = false;
    MLabel *label = controller->label();
    if (label != NULL) {
        QVariant originalVisibility = label->property(ORIGINAL_VISIBILITY_PROPERTY);
        label->setVisible(originalVisibility.isValid() ? originalVisibility.toBool() : true);
    }
    clearCache();
}

void SwipeLauncherButtonView::clearCache()
{
    if (!cache.isNull()) {
        cache = QPixmap();
    }
}

bool SwipeLauncherButtonView::isCached() const
{
    return !cache.isNull();
}

M_REGISTER_VIEW_NEW(SwipeLauncherButtonView, SwipeLauncherButton)
