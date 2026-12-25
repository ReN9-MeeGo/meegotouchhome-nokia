#ifndef SWIPELAUNCHERFOLDERCONTAINER_H_
#define SWIPELAUNCHERFOLDERCONTAINER_H_

#include <MStylableWidget>
#include <QPixmap>
#include <QSharedPointer>
#include <QSize>
#include "swipelauncherfoldercontainerstyle.h"

class LauncherPage;
class MTextEdit;
class MWidgetController;
class QGraphicsLinearLayout;
class QParallelAnimationGroup;
class QPropertyAnimation;
class SwipeLauncherPage;

// sizeof 0x80
class SwipeLauncherFolderContainer : public MStylableWidget
{
    Q_OBJECT
    M_STYLABLE_WIDGET(SwipeLauncherFolderContainerStyle)

public:
    SwipeLauncherFolderContainer(QGraphicsItem *parent = NULL);
    virtual ~SwipeLauncherFolderContainer();
    virtual bool eventFilter(QObject *watched, QEvent *event);
    void openFolder(const QSharedPointer<LauncherPage> &folderPage, const QString &name);
    void setEditMode(bool enabled);
    bool isClosing() const;
    QSharedPointer<SwipeLauncherPage> folderPage() const;

signals:
    void folderNameChanged(const QSharedPointer<LauncherPage> &page, const QString &newFolderName);
    void tapAndHoldGestureFinished(bool);
    void inputMethodAboutToBeShown();
    void inputMethodAboutToBeHidden();

public slots:
    void adjustContentSize();
    void animatedAdjustContentSize();
    QRectF contentGeometry();
    void setContentPosition(const QPointF &contentPosition);
    void closeFolder();
    void showInputMethod();
    void hideInputMethod();
    void startOpenAnimation();
    void startCloseAnimation();
    void enableNameEdit();
    void disableNameEdit();

private slots:
    void updateFolderName();
    void finishCloseFolder();

protected:
    virtual void retranslateUi();
    virtual void tapAndHoldGestureEvent(QGestureEvent *event, QTapAndHoldGesture *gesture);
    virtual void mousePressEvent(QGraphicsSceneMouseEvent *event);
    virtual void applyStyle();
    virtual void drawBackground(QPainter *painter, const QStyleOptionGraphicsItem *option) const;
    virtual void drawForeground(QPainter *painter, const QStyleOptionGraphicsItem *option) const;

private:
    void releasePage();
    bool contentContains(const QPointF &scenePosition);
    void updateGradientPixmaps(const QPixmap *gradient, const QSize &size);
    QPixmap createArrowPixmap(const QSize &size);

    QSharedPointer<SwipeLauncherPage> page;  // 0x20
    MWidgetController *contentShape;         // 0x28
    MWidgetController *contentWidget;        // 0x2c
    QGraphicsLinearLayout *contentLayout;    // 0x30
    MTextEdit *nameEdit;                     // 0x34
    QString folderName;                      // 0x38
    QPixmap arrowPixmap;                     // 0x3c
    QPixmap topGradientPixmap;                    // 0x48
    QPixmap bottomGradientPixmap;                    // 0x54
    int borderWidth;                         // 0x60
    QSize gradientSize;                      // 0x64
    qreal contentPosition;                   // 0x6c
    QPropertyAnimation *geometryAnimation;   // 0x70
    QPropertyAnimation *opacityAnimation;    // 0x74
    QParallelAnimationGroup *animationGroup; // 0x78
    int inputMethodAttributeExtensionId;     // 0x7c
};

#endif /* SWIPELAUNCHERFOLDERCONTAINER_H_ */
