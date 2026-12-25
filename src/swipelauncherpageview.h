#ifndef SWIPELAUNCHERPAGEVIEW_H_
#define SWIPELAUNCHERPAGEVIEW_H_

#include <MWidgetView>
#include <QPointF>
#include <QSizeF>
#include <QTimer>
#include "swipelauncherpagemodel.h"
#include "swipelauncherpagestyle.h"

class MFlowLayoutPolicy;
class LauncherButton;
class MLayout;
class QPropertyAnimation;
class SwipeLauncherFolderContainer;
class SwipeLauncherLayoutAnimation;
class SwipeLauncherPage;
class SwipePannableViewport;

// sizeof 0x60
class SwipeLauncherPageView : public MWidgetView
{
    Q_OBJECT
    M_VIEW(SwipeLauncherPageModel, SwipeLauncherPageStyle)

public:
    SwipeLauncherPageView(SwipeLauncherPage *controller);
    virtual ~SwipeLauncherPageView();

signals:
    void stopPagedPanningRequested();

public slots:
    void updateViewportHeight();
    void updateFolderContainerHeight();
    void extendViewportRange();
    void removeViewportRangeExtension();
    void prepareForInputMethodToBeShown();
    void prepareForInputMethodToBeHidden();
    void enablePositionIndicator();
    void disablePositionIndicator();

protected slots:
    virtual void updateData(const QList<const char *> &modifications);

private slots:
    void focusToButton(const QString &desktopEntryPath);
    void resetViewportPosition();
    void dragPan();
    void updateFolderContentPosition();
    void focusFolderContainerToOpenFolderButton(bool animate = false);

protected:
    virtual QSizeF sizeHint(Qt::SizeHint which, const QSizeF &constraint = QSizeF()) const;
    virtual void mousePressEvent(QGraphicsSceneMouseEvent *event);
    virtual void mouseMoveEvent(QGraphicsSceneMouseEvent *event);
    virtual void setupModel();
    virtual void applyStyle();

private:
    void updateLayoutFromModel();
    void removeButtonFromLayout(LauncherButton *button);
    //! Puts every button above the ones behind it in the list
    void updateZValues();
    void moveDraggedButton(const QPointF &offset);
    void stopPanning();
    void panTo(const QPointF &position);
    void panToButton(LauncherButton *button);
    QPointF positionForButton(LauncherButton *button);
    void restorePositionBeforeFolder();
    //! Distance to pan so that the content of the open folder fits on the page
    qreal folderPanOffset();

    QTimer dragPanTimer;                           // 0xc
    qreal dragPanSpeed;                            // 0x24
    QPointF lastDragPosition;                      // 0x28
    QPointF currentDragPosition;                   // 0x30
    MWidgetController *pannedWidget;                // 0x38
    SwipePannableViewport *viewport;               // 0x3c
    SwipeLauncherLayoutAnimation *layoutAnimation; // 0x40
    SwipeLauncherPage *controller;                 // 0x44
    MLayout *layout;                               // 0x48
    MFlowLayoutPolicy *layoutPolicy;               // 0x4c
    SwipeLauncherFolderContainer *folderContainer; // 0x50
    //! Vertical viewport positions to return to, -1 if there is none
    qreal positionBeforeFolder;                    // 0x54
    qreal positionBeforeInputMethod;               // 0x58
    QPropertyAnimation *positionAnimation;         // 0x5c
};

#endif /* SWIPELAUNCHERPAGEVIEW_H_ */
