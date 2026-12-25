#ifndef SWIPELAUNCHERPAGE_H_
#define SWIPELAUNCHERPAGE_H_

#include <QPointF>
#include <QTimer>
#include <launcherpage.h>
#include "swipelauncherpagemodel.h"

// sizeof 0x44
class SwipeLauncherPage : public LauncherPage
{
    Q_OBJECT
    M_CONTROLLER(SwipeLauncherPage)

public:
    SwipeLauncherPage(MWidget *parent = NULL);
    virtual ~SwipeLauncherPage();
    virtual void removeButton(QSharedPointer<LauncherButton> button);
    void setPositionIndicatorVisible(bool visible);
    void setViewportClippingEnabled(bool enabled);
    bool isButtonBeingDragged();
    virtual bool updateButton(const QSharedPointer<MDesktopEntry> &entry);

signals:
    void focusToButtonRequested(const QString &desktopFileEntry);
    void resetPositionRequested();
    void buttonMoved(LauncherPage *page);
    void buttonClosed(const QString &closedButtonEntry);
    void buttonDroppedToFolder(QSharedPointer<LauncherButton> button, const QString &directoryEntry);
    void buttonDraggedOutOfFolder(QSharedPointer<LauncherButton> button);
    void buttonDroppedOutOfFolder(QSharedPointer<LauncherButton> button);
    void buttonListChanged();
    void tapAndHoldGestureFinished(bool);
    void tapGestureOnPage();
    void folderNameChanged(const QSharedPointer<LauncherPage> &page, const QString &newFolderName);
    void buttonDragStarted();
    void buttonDragEnded();
    void openFolderButtonTransformedPositionChanged();

public slots:
    void startDragButtonAt(const QPointF &scenePosition);
    void openFolder(const QString &directoryEntryPath);
    void closeFolder();
    void resetViewportPosition();
    void dropButtonIntoFolder();

protected slots:
    virtual void updateData(const QList<const char *> &modifications);

private slots:
    void removeClosedButton();
    bool dragButtonToMainPage(bool dropButton = false);

protected:
    virtual QVariant itemChange(GraphicsItemChange change, const QVariant &value);
    virtual void cancelEvent(MCancelEvent *event);
    virtual void tapAndHoldGestureEvent(QGestureEvent *event, QTapAndHoldGesture *gesture);
    virtual void panGestureEvent(QGestureEvent *event, QPanGesture *gesture);
    virtual void tapGestureEvent(QGestureEvent *event, QTapGesture *gesture);
    virtual void mousePressEvent(QGraphicsSceneMouseEvent *event);
    virtual void mouseReleaseEvent(QGraphicsSceneMouseEvent *event);
    virtual void mouseMoveEvent(QGraphicsSceneMouseEvent *event);

private:
    int placeholderPosition;                   // 0x1c
    QPointF pressPosition;                     // 0x20
    MWidgetController *draggedButtonContainer; // 0x28
    QTimer dragToMainPageTimer;                // 0x2c
};

#endif /* SWIPELAUNCHERPAGE_H_ */
