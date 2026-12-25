#ifndef SWIPELAUNCHERPAGE_H_
#define SWIPELAUNCHERPAGE_H_

#include <QPointF>
#include <QTimer>
#include <launcherpage.h>
#include "swipelauncherpagemodel.h"

class SwipeLauncherFolderContainer;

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
    void setEditModeEnabled(bool enabled);
    //! Takes the button out of the layout and returns it, to be dragged with startDrag()
    QSharedPointer<LauncherButton> detachButton(const QString &desktopEntryPath);
    void startDrag(const QSharedPointer<LauncherButton> &button);
    void updateDrag();
    //! Drops the dragged button. Returns false if there was none
    bool finishDrag();
    bool finishDragOf(const QString &desktopEntryPath);
    void takeFolderContainer();
    bool isFolderContainerOwner();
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
    bool finishDragOnEvent(QEvent *event);
    void startDropIntoFolder();
    void resetDrag();
    void placeButton(const QSharedPointer<LauncherButton> &button);
    QSharedPointer<LauncherButton> buttonAt(const QPointF &position);
    QSharedPointer<LauncherButton> buttonAt(const QPointF &position, int margin);
    QSharedPointer<LauncherButton> buttonAtScenePosition(const QPointF &scenePosition);
    QSharedPointer<LauncherButton> nearestButton(const QPointF &position);
    void setButtonsEditMode(SwipeLauncherButtonModel::EditModeState editMode);
    void setButtonsEditModeEnabled(bool enabled);
    void setButtonsVisualMode(SwipeLauncherButtonModel::VisualModeState visualMode);
    void indicateFoldering(const QSharedPointer<SwipeLauncherFolderButton> &folderButton);
    void stopIndicatingFoldering();

    //! Shows the open folder, one for all pages
    static QSharedPointer<SwipeLauncherFolderContainer> folderContainer;

    int placeholderPosition;                   // 0x1c
    QPointF pressPosition;                     // 0x20
    MWidgetController *pannedWidget;           // 0x28
    QTimer dragToMainPageTimer;                // 0x2c

    friend class SwipeLauncherPageView;
};

#endif /* SWIPELAUNCHERPAGE_H_ */
