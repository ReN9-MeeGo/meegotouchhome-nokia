#include "swipelauncherfoldercontainer.h"
#include "swipelauncherpage.h"
#include "mainwindow.h"
#include <MInputMethodState>
#include <MTextEdit>
#include <MWidgetCreator>
#include <QGestureEvent>
#include <QGraphicsLinearLayout>
#include <QGraphicsScene>
#include <QGraphicsSceneMouseEvent>
#include <QPainter>
#include <QParallelAnimationGroup>
#include <QPropertyAnimation>
#include <QTapAndHoldGesture>

// More buttons than this do not fit without scrolling
static const int POSITION_INDICATOR_BUTTON_COUNT = 12;

M_REGISTER_WIDGET_NO_CREATE(SwipeLauncherFolderContainer)

SwipeLauncherFolderContainer::SwipeLauncherFolderContainer(QGraphicsItem *parent) :
    MStylableWidget(parent),
    page(NULL),
    contentShape(new MWidgetController(this)),
    contentWidget(new MWidgetController(contentShape)),
    contentLayout(new QGraphicsLinearLayout(Qt::Vertical)),
    nameEdit(new MTextEdit(MTextEditModel::SingleLine, "", this)),
    borderWidth(1),
    geometryAnimation(new QPropertyAnimation(contentShape, "geometry", this)),
    opacityAnimation(new QPropertyAnimation(contentShape, "opacity", this)),
    animationGroup(new QParallelAnimationGroup(this)),
    inputMethodAttributeExtensionId(MInputMethodState::instance()->registerAttributeExtension(QString()))
{
    contentLayout->setContentsMargins(0, 0, 0, 0);
    contentLayout->addItem(nameEdit);

    nameEdit->attachToolbar(inputMethodAttributeExtensionId);
    MInputMethodState::instance()->setExtendedAttribute(inputMethodAttributeExtensionId, "/keys", "actionKey", "highlighted", true);
    nameEdit->setAutoSipEnabled(false);
    nameEdit->setTextInteractionFlags(Qt::TextEditorInteraction);
    nameEdit->setInputMethodCorrectionEnabled(false);
    nameEdit->setInputMethodPredictionEnabled(false);
    nameEdit->setStyleName("folderNameWidget");
    nameEdit->setFocusPolicy(Qt::NoFocus);

    MainWindow::instance()->installEventFilter(this);

    contentWidget->setStyleName("folderContainerContentWidget");
    contentWidget->setLayout(contentLayout);

    QGraphicsLinearLayout *shapeLayout = new QGraphicsLinearLayout(Qt::Vertical);
    shapeLayout->setContentsMargins(0, 0, 0, 0);
    shapeLayout->addItem(contentWidget);
    contentShape->setLayout(shapeLayout);
    contentShape->setFlag(QGraphicsItem::ItemClipsToShape);
    contentShape->setFlag(QGraphicsItem::ItemClipsChildrenToShape);
    contentShape->setStyleName("folderContainerContentShapeWidget");

    setVisible(false);

    connect(nameEdit, SIGNAL(gainedFocus(Qt::FocusReason)), this, SLOT(showInputMethod()));
    connect(nameEdit, SIGNAL(lostFocus(Qt::FocusReason)), this, SLOT(hideInputMethod()));
    connect(nameEdit, SIGNAL(lostFocus(Qt::FocusReason)), this, SLOT(updateFolderName()));
    connect(nameEdit, SIGNAL(returnPressed()), this, SLOT(hideInputMethod()));

    animationGroup->addAnimation(geometryAnimation);
    animationGroup->addAnimation(opacityAnimation);

    retranslateUi();
}

SwipeLauncherFolderContainer::~SwipeLauncherFolderContainer()
{
}

void SwipeLauncherFolderContainer::openFolder(const QSharedPointer<LauncherPage> &folderPage, const QString &name)
{
    releasePage();

    folderName = name;
    if (!folderName.isEmpty()) {
        nameEdit->setText(folderName);
    }

    page = folderPage.staticCast<SwipeLauncherPage>();
    connect(this, SIGNAL(folderNameChanged(const QSharedPointer<LauncherPage> &, const QString &)),
            page.data(), SIGNAL(folderNameChanged(const QSharedPointer<LauncherPage> &, const QString &)));
    connect(page.data(), SIGNAL(buttonDragStarted()), this, SLOT(disableNameEdit()));
    connect(page.data(), SIGNAL(buttonDragEnded()), this, SLOT(enableNameEdit()));
    page->setViewportClippingEnabled(true);

    nameEdit->setText(folderName);
    page->setVisible(true);
    contentLayout->addItem(folderPage.data());

    QList<QSharedPointer<LauncherButton> > buttons(page->model()->launcherButtons());
    page->setPositionIndicatorVisible(buttons.count() > POSITION_INDICATOR_BUTTON_COUNT);

    setVisible(true);
    adjustContentSize();
    grabGesture(Qt::TapAndHoldGesture);
}

void SwipeLauncherFolderContainer::finishCloseFolder()
{
    disconnect(animationGroup, SIGNAL(finished()), this, SLOT(finishCloseFolder()));
    releasePage();
    ungrabGesture(Qt::TapAndHoldGesture);
    setVisible(false);
}

void SwipeLauncherFolderContainer::releasePage()
{
    if (!page.isNull()) {
        page->resetViewportPosition();
        updateFolderName();
        contentLayout->removeItem(page.data());
        page->setVisible(false);
        disconnect(this, SIGNAL(folderNameChanged(const QSharedPointer<LauncherPage> &, const QString &)),
                   page.data(), SIGNAL(folderNameChanged(const QSharedPointer<LauncherPage> &, const QString &)));
        disconnect(page.data(), SIGNAL(buttonDragStarted()), this, SLOT(disableNameEdit()));
        disconnect(page.data(), SIGNAL(buttonDragEnded()), this, SLOT(enableNameEdit()));
        page.clear();
        nameEdit->clear();
    }
}

void SwipeLauncherFolderContainer::updateFolderName()
{
    QString newName = nameEdit->text();
    if (folderName != newName) {
        if (!newName.isEmpty()) {
            emit folderNameChanged(page, newName);
            folderName = newName;
        } else {
            nameEdit->setText(folderName);
        }
    }
}

void SwipeLauncherFolderContainer::retranslateUi()
{
    //% "Done"
    MInputMethodState::instance()->setExtendedAttribute(inputMethodAttributeExtensionId, "/keys", "actionKey", "label", qtTrId("qtn_comm_command_done"));
    //% "New folder"
    nameEdit->setPrompt(qtTrId("qtn_home_launcher_folder_default_name"));
}

void SwipeLauncherFolderContainer::setEditMode(bool enabled)
{
    if (enabled && (page.isNull() || !page->isButtonBeingDragged())) {
        enableNameEdit();
    } else {
        disableNameEdit();
    }
    nameEdit->setStyleName(enabled ? "folderNameWidgetEditMode" : "folderNameWidget");
    nameEdit->setFocusPolicy(enabled ? Qt::ClickFocus : Qt::NoFocus);
}

bool SwipeLauncherFolderContainer::eventFilter(QObject *watched, QEvent *event)
{
    if (watched == MainWindow::instance() && event->type() == QEvent::KeyPress && nameEdit->hasFocus()) {
        nameEdit->scene()->sendEvent(nameEdit, event);
        return true;
    }
    return false;
}

void SwipeLauncherFolderContainer::closeFolder()
{
    page->setPositionIndicatorVisible(false);
    startCloseAnimation();
}

void SwipeLauncherFolderContainer::tapAndHoldGestureEvent(QGestureEvent *event, QTapAndHoldGesture *gesture)
{
    if (gesture->state() == Qt::GestureFinished && contentContains(gesture->position())) {
        emit tapAndHoldGestureFinished(false);
    }
    event->accept();
}

bool SwipeLauncherFolderContainer::contentContains(const QPointF &scenePosition)
{
    QPointF position = contentWidget->mapFromScene(scenePosition);
    return contentWidget->contains(position);
}

void SwipeLauncherFolderContainer::drawBackground(QPainter *painter, const QStyleOptionGraphicsItem *option) const
{
    MStylableWidget::drawBackground(painter, option);

    if (!topGradientPixmap.isNull() && !bottomGradientPixmap.isNull()) {
        QRectF geometry = contentShape->geometry();
        QPointF topPosition(geometry.x(), geometry.y() - gradientSize.height() - borderWidth);
        QPointF bottomPosition(geometry.x(), geometry.bottom() + borderWidth);
        painter->save();
        painter->setOpacity(contentShape->effectiveOpacity());
        painter->drawTiledPixmap(QRectF(topPosition, gradientSize), topGradientPixmap);
        painter->drawTiledPixmap(QRectF(bottomPosition, gradientSize), bottomGradientPixmap);
        painter->restore();
    }
}

void SwipeLauncherFolderContainer::drawForeground(QPainter *painter, const QStyleOptionGraphicsItem *option) const
{
    MStylableWidget::drawForeground(painter, option);

    QRectF geometry = contentShape->geometry();
    QLine topLine(geometry.left(), geometry.top() - borderWidth, geometry.right(), geometry.top() - borderWidth);
    QLine bottomLine(geometry.left(), geometry.bottom(), geometry.right(), geometry.bottom());
    QPointF arrowPosition(contentPosition - arrowPixmap.width() / 2, geometry.top() - arrowPixmap.height());

    QPen pen;
    pen.setColor(Qt::white);
    pen.setWidth(borderWidth);

    painter->save();
    painter->setOpacity(contentShape->effectiveOpacity());
    painter->setPen(pen);
    painter->drawLine(topLine);
    painter->drawLine(bottomLine);
    painter->drawPixmap(arrowPosition, arrowPixmap);
    painter->restore();
}

void SwipeLauncherFolderContainer::applyStyle()
{
    borderWidth = style()->folderBorderWidth();
    gradientSize = style()->folderGradientSize();
    updateGradientPixmaps(style()->folderGradientImage(), gradientSize);
    arrowPixmap = createArrowPixmap(style()->folderArrowHeadSize());

    geometryAnimation->setDuration(style()->sizeChangeAnimationDuration());
    geometryAnimation->setEasingCurve(style()->sizeChangeAnimationCurve());
    opacityAnimation->setDuration(style()->sizeChangeAnimationDuration());
}

QPixmap SwipeLauncherFolderContainer::createArrowPixmap(const QSize &size)
{
    const QPointF head[] = { QPointF(0, size.height()), QPointF(size.width() / 2, 0), QPointF(size.width(), size.height()) };
    const QLineF edges[] = { QLineF(0, size.height(), size.width() / 2, 0), QLineF(size.width() / 2, 0, size.width(), size.height()) };

    QPixmap pixmap(size.width(), size.height());
    pixmap.fill(Qt::transparent);
    QPainter painter(&pixmap);
    painter.setRenderHint(QPainter::Antialiasing);

    QPen pen;
    pen.setColor(Qt::black);
    painter.setPen(pen);
    painter.setBrush(Qt::black);
    painter.drawPolygon(head, 3);

    pen.setWidth(borderWidth);
    pen.setColor(Qt::white);
    painter.setPen(pen);
    painter.drawLines(edges, 2);
    return pixmap;
}

void SwipeLauncherFolderContainer::updateGradientPixmaps(const QPixmap *gradient, const QSize &size)
{
    if (gradient != NULL) {
        bottomGradientPixmap = gradient->scaled(gradient->width(), size.height(), Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
        topGradientPixmap = bottomGradientPixmap.transformed(QTransform::fromScale(1, -1));
    }
}

void SwipeLauncherFolderContainer::setContentPosition(const QPointF &contentPosition)
{
    this->contentPosition = contentPosition.x();
    contentShape->setPos(0, contentPosition.y());
}

void SwipeLauncherFolderContainer::animatedAdjustContentSize()
{
    if (!isClosing()) {
        animationGroup->stop();

        QRectF oldGeometry = contentShape->geometry();
        adjustContentSize();
        QRectF newGeometry = contentShape->geometry();

        geometryAnimation->setStartValue(oldGeometry);
        geometryAnimation->setEndValue(newGeometry);
        opacityAnimation->setStartValue(contentShape->opacity());
        opacityAnimation->setEndValue(contentShape->opacity());
        animationGroup->start();
    }
}

void SwipeLauncherFolderContainer::adjustContentSize()
{
    if (!page.isNull()) {
        page->adjustSize();
        contentWidget->adjustSize();
        contentShape->adjustSize();
    }
}

void SwipeLauncherFolderContainer::showInputMethod()
{
    emit inputMethodAboutToBeShown();
    MInputMethodState::requestSoftwareInputPanel();
}

void SwipeLauncherFolderContainer::hideInputMethod()
{
    emit inputMethodAboutToBeHidden();
    MInputMethodState::closeSoftwareInputPanel();
    if (nameEdit->hasFocus()) {
        nameEdit->clearFocus();
    }
}

void SwipeLauncherFolderContainer::startOpenAnimation()
{
    animationGroup->stop();
    disconnect(animationGroup, SIGNAL(finished()), this, SLOT(finishCloseFolder()));

    QRectF startGeometry(contentShape->geometry().topLeft(), QSizeF(contentShape->geometry().width(), 0));
    geometryAnimation->setStartValue(startGeometry);
    geometryAnimation->setEndValue(contentShape->geometry());
    opacityAnimation->setStartValue(style()->openAnimationStartOpacity());
    opacityAnimation->setEndValue(qreal(1.0));
    opacityAnimation->setEasingCurve(style()->openAnimationOpacityCurve());
    animationGroup->start();
}

void SwipeLauncherFolderContainer::startCloseAnimation()
{
    animationGroup->stop();
    connect(animationGroup, SIGNAL(finished()), this, SLOT(finishCloseFolder()), Qt::UniqueConnection);

    QRectF endGeometry(contentShape->geometry().topLeft(), QSizeF(contentShape->geometry().width(), 0));
    geometryAnimation->setStartValue(contentShape->geometry());
    geometryAnimation->setEndValue(endGeometry);
    opacityAnimation->setStartValue(contentShape->opacity());
    opacityAnimation->setEndValue(style()->closeAnimationTargetOpacity());
    opacityAnimation->setEasingCurve(style()->closeAnimationOpacityCurve());
    animationGroup->start();
}

QRectF SwipeLauncherFolderContainer::contentGeometry()
{
    return contentShape->geometry();
}

void SwipeLauncherFolderContainer::enableNameEdit()
{
    nameEdit->setReadOnly(false);
}

void SwipeLauncherFolderContainer::disableNameEdit()
{
    nameEdit->setReadOnly(true);
}

bool SwipeLauncherFolderContainer::isClosing() const
{
    return animationGroup->state() == QAbstractAnimation::Running && geometryAnimation->endValue().toRectF().height() == 0;
}

QSharedPointer<SwipeLauncherPage> SwipeLauncherFolderContainer::folderPage() const
{
    return page;
}

void SwipeLauncherFolderContainer::mousePressEvent(QGraphicsSceneMouseEvent *event)
{
    event->accept();
}
