#include <QApplication>
#include <QEvent>
#include <QGraphicsLinearLayout>
#include <QParallelAnimationGroup>
#include <QPropertyAnimation>
#include <QPainter>
#include <QX11Info>
#include <qdrawutil.h>
#include <MSceneManager>
#include <MViewCreator>
#include "swipeswitcherbuttonview.h"
#include "swipeswitcherbutton.h"
#include "swipeclosebutton.h"
#include "imageblur.h"

// The shadow is the same for every button
static QSharedPointer<QPixmap> shadowPixmap;
static Atom statusBarGeometryAtom = 0;
static SwipeSwitcherButtonAnimationState animationState;

class SwipeSwitcherButtonViewXEventListener : public SwitcherButtonViewXEventListener
{
    SwipeSwitcherButtonView &parent;

public:
    SwipeSwitcherButtonViewXEventListener(SwipeSwitcherButtonView &parent) :
        SwitcherButtonViewXEventListener(parent),
        parent(parent)
    {
    }

    virtual ~SwipeSwitcherButtonViewXEventListener()
    {
    }

    virtual bool handleXEvent(const XEvent &event)
    {
        bool handled = SwitcherButtonViewXEventListener::handleXEvent(event);
        if (!handled && event.type == PropertyNotify) {
            handled = parent.windowPropertyChanged(event.xproperty.window, event.xproperty.atom);
        }
        return handled;
    }
};

M_REGISTER_VIEW_NEW(SwipeSwitcherButtonView, SwipeSwitcherButton)

void SwipeSwitcherButtonView::applyStyle()
{
    SwitcherButtonView::applyStyle();

    opacityAnimation->setEasingCurve(style()->animationCurve());
    brightnessAnimation->setDuration(style()->editModeAnimationDuration());
    brightnessAnimation->setEasingCurve(style()->editModeAnimationCurve());
    currentBrightness = model()->editModeEnabled() ? style()->editModeBrightness() : style()->brightness();
    animationTimer.setInterval(style()->hideDelay());

    if (shadowPixmap.isNull()) {
        int radius = style()->cornerRadius();
        int size = radius * 2 + 1;
        QImage image(QSize(size, size), QImage::Format_ARGB32);
        image.fill(0);

        QPainter painter(&image);
        QPainterPath path;
        path.addRoundedRect(QRectF(0, 0, size, size), radius, radius);
        painter.fillPath(path, QColor(0, 0, 0, 255 * style()->shadowStrength()));
        painter.end();

        image = blurredImage(image, style()->shadowRadius(), Qt::black);
        shadowPixmap = QSharedPointer<QPixmap>(new QPixmap(QPixmap::fromImage(image)));
    }
}

SwipeSwitcherButtonView::SwipeSwitcherButtonView(SwipeSwitcherButton *controller) :
    SwitcherButtonView(controller),
    animationGroup(new QParallelAnimationGroup(this)),
    opacityAnimation(new QPropertyAnimation(controller, "opacity", this)),
    scaleAnimation(new QPropertyAnimation(controller, "scale", this)),
    brightnessAnimation(new QPropertyAnimation(this, "brightness", this)),
    currentBrightness(1.0),
    windowHasStatusBar(true)
{
    createCloseButton();

    connect(this, SIGNAL(buttonHidden()), controller, SIGNAL(buttonHidden()));
    connect(this, SIGNAL(buttonClosed()), controller, SIGNAL(buttonClosed()));

    animationGroup->addAnimation(opacityAnimation);
    animationGroup->addAnimation(scaleAnimation);
    connect(animationGroup, SIGNAL(finished()), &animationState, SLOT(setAnimationState()));
    connect(animationGroup, SIGNAL(finished()), this, SLOT(informStateAnimated()), Qt::QueuedConnection);

    connect(&animationTimer, SIGNAL(timeout()), this, SIGNAL(buttonHidden()));
    animationTimer.setSingleShot(true);

    if (statusBarGeometryAtom == 0) {
        statusBarGeometryAtom = X11Wrapper::XInternAtom(QX11Info::display(), "_MEEGOTOUCH_MSTATUSBAR_GEOMETRY", False);
    }

    xEventListener = QSharedPointer<XEventListener>(new SwipeSwitcherButtonViewXEventListener(*this));
}

void SwipeSwitcherButtonView::setupModel()
{
    SwitcherButtonView::setupModel();
    windowHasStatusBar = queryWindowHasStatusBar();
    updateData(QList<const char *>() << SwipeSwitcherButtonModel::EditModeEnabled);
}

void SwipeSwitcherButtonView::updateData(const QList<const char *> &modifications)
{
    SwitcherButtonView::updateData(modifications);

    foreach (const char *member, modifications) {
        if (member == SwitcherButtonModel::XWindow) {
            windowHasStatusBar = queryWindowHasStatusBar();
        } else if (member == SwipeSwitcherButtonModel::EditModeEnabled) {
            setEditMode(model()->editModeEnabled());
        } else if (member == MWidgetModel::StyleName) {
            closeButton->setStyleName(model()->styleName() + "CloseButton");
        } else if (member == SwipeSwitcherButtonModel::ButtonState) {
            switch (model()->buttonState()) {
            case SwipeSwitcherButtonModel::Normal:
                runShowAnimation();
                break;
            case SwipeSwitcherButtonModel::Closed:
                closeButton->deactivate();
                closeButton->setVisible(false);
                // fall through
            case SwipeSwitcherButtonModel::Hidden:
                runHideAnimation();
                break;
            }
        }
    }
}

SwipeSwitcherButtonView::~SwipeSwitcherButtonView()
{
    delete closeButton;
}

void SwipeSwitcherButtonView::createCloseButton()
{
    QGraphicsLinearLayout *layout = new QGraphicsLinearLayout(Qt::Horizontal, controller);
    layout->setContentsMargins(0, 0, 0, 0);
    closeButton = new SwipeCloseButton(controller);
    connect(closeButton, SIGNAL(clicked()), controller, SLOT(closeButton()));
    layout->addStretch();
    layout->addItem(closeButton);
    layout->setAlignment(closeButton, Qt::AlignTop | Qt::AlignRight);
    controller->setLayout(layout);
}

bool SwipeSwitcherButtonView::event(QEvent *event)
{
    if (event->type() == QEvent::TouchBegin) {
        event->accept();
        return true;
    }
    return SwitcherButtonView::event(event);
}

void SwipeSwitcherButtonView::setEditMode(bool enabled)
{
    brightnessAnimation->setStartValue(enabled ? style()->brightness() : style()->editModeBrightness());
    brightnessAnimation->setEndValue(enabled ? style()->editModeBrightness() : style()->brightness());
    brightnessAnimation->start();
    closeButton->setActive(enabled);
}

void SwipeSwitcherButtonView::runShowAnimation()
{
    scaleAnimation->setStartValue(style()->scaleAnimationFinalScale());
    scaleAnimation->setEndValue(qreal(1.0));
    scaleAnimation->setDuration(style()->incomingAnimationDuration());
    scaleAnimation->setEasingCurve(style()->incomingAnimationCurve());
    opacityAnimation->setStartValue(qreal(0.0));
    opacityAnimation->setEndValue(qreal(1.0));
    opacityAnimation->setDuration(style()->incomingAnimationDuration());
    opacityAnimation->setEasingCurve(style()->incomingAnimationCurve());
    runAnimation();
}

void SwipeSwitcherButtonView::runHideAnimation()
{
    scaleAnimation->setStartValue(qreal(1.0));
    scaleAnimation->setEndValue(style()->scaleAnimationFinalScale());
    QEasingCurve curve(style()->animationCurve());
    curve.setOvershoot(style()->animationCurveOvershoot());
    scaleAnimation->setDuration(style()->outgoingAnimationDuration());
    scaleAnimation->setEasingCurve(curve);
    opacityAnimation->setStartValue(qreal(1.0));
    opacityAnimation->setEndValue(qreal(0.0));
    opacityAnimation->setDuration(style()->outgoingAnimationDuration());
    opacityAnimation->setEasingCurve(style()->animationCurve());
    runAnimation();
}

void SwipeSwitcherButtonView::runAnimation()
{
    animationTimer.stop();
    controller->setTransformOriginPoint(controller->rect().center());
    animationGroup->start();
    animationState.setAnimationState(true);
}

void SwipeSwitcherButtonView::informStateAnimated()
{
    switch (model()->buttonState()) {
    case SwipeSwitcherButtonModel::Normal:
        static_cast<SwipeSwitcherButton *>(controller)->onDisplayChangeEvent();
        break;
    case SwipeSwitcherButtonModel::Hidden:
        animationTimer.start();
        break;
    case SwipeSwitcherButtonModel::Closed:
        if (!model()->windowClosed()) {
            QTimer::singleShot(model()->windowCloseDelay(), controller, SLOT(close()));
        }
        emit buttonClosed();
        break;
    }
}

bool SwipeSwitcherButtonView::windowPropertyChanged(Window window, Atom property)
{
    if (window == model()->xWindow() && statusBarGeometryAtom == property) {
        windowHasStatusBar = queryWindowHasStatusBar();
    }
    return false;
}

bool SwipeSwitcherButtonView::queryWindowHasStatusBar() const
{
    int format;
    Atom type = 0;
    unsigned long count;
    unsigned long bytesAfter;
    unsigned char *data = NULL;
    int status = X11Wrapper::XGetWindowProperty(QX11Info::display(), model()->xWindow(), statusBarGeometryAtom, 0, 1, False,
                                       XA_ATOM, &type, &format, &count, &bytesAfter, &data);
    if (status == Success) {
        X11Wrapper::XFree(data);
    }
    return status == Success && type == XA_CARDINAL;
}

QPainterPath SwipeSwitcherButtonView::shape() const
{
    QPainterPath path;
    path.addRoundRect(boundingRect(), style()->cornerRadius());
    return path;
}

void SwipeSwitcherButtonView::drawBackground(QPainter *painter, const QStyleOptionGraphicsItem *) const
{
    QT_TRY {
        painter->setRenderHint(QPainter::SmoothPixmapTransform);

        QRect target(thumbnailPosition(), style()->iconSize());
        QSize source(qWindowPixmap.width(), qWindowPixmap.height());
        if ((source.width() > source.height()) != (target.width() > target.height())) {
            source.transpose();
        }

        int top = 0;
        if (windowHasStatusBar) {
            int croppingTop = style()->croppingTop();
            top = croppingTop;
            source.setHeight(source.height() - croppingTop);
        }
        qreal scaleX = target.width() / qreal(source.width());
        qreal scaleY = target.height() / qreal(source.height());

        if (model()->shadowEnabled()) {
            int radius = style()->shadowRadius();
            QRect shadowRect = painter->transform().mapRect(target).adjusted(-radius, -radius, radius, radius);
            QTransform transform = painter->transform();
            painter->resetTransform();
            qDrawBorderPixmap(painter, shadowRect, QMargins(radius, radius, radius, radius), *shadowPixmap);
            painter->setTransform(transform);
        }

        QBrush brush(qWindowPixmap);
        brush.setTransform(QTransform().scale(scaleX, scaleY).translate(0, -top).rotate(-controller->sceneManager()->orientationAngle()));

        QPainterPath path;
        qreal radius = style()->cornerRadius();
        path.addRoundedRect(target, radius, radius);
        painter->fillPath(path, brush);

        // Draw a translucent layer over the thumbnail to darken or lighten it
        qreal brightness = currentBrightness * model()->brightness();
        if (brightness != 1.0) {
            bool dark = brightness < 1.0;
            QColor color(dark ? Qt::black : Qt::white);
            qreal alpha = dark ? 1.0f - brightness : brightness - 1.0f;
            color.setAlpha(alpha * 255);
            QPainterPath path;
            path.addRoundedRect(target.adjusted(-1, -1, 1, 1), radius, radius);
            painter->fillPath(path, color);
        }
    } QT_CATCH (std::bad_alloc e) {
        // XGetImage() failed, the window has been already unmapped.
    }

    updateXWindowIconGeometryIfNecessary();
}

void SwipeSwitcherButtonAnimationState::setAnimationState(bool animating)
{
    connect(this, SIGNAL(animationStateChanged(bool)), qApp, SLOT(applyPanningState(bool)), Qt::UniqueConnection);
    emit animationStateChanged(animating);
}

qreal SwipeSwitcherButtonView::brightness() const
{
    return currentBrightness;
}

void SwipeSwitcherButtonView::setBrightness(qreal brightness)
{
    currentBrightness = brightness;
}
