#ifndef SWIPELAUNCHERVIEW_H_
#define SWIPELAUNCHERVIEW_H_

#include <MWidgetView>
#include "swipelaunchermodel.h"
#include "swipelauncherstyle.h"

class ItemTransformAnchor;
class MAction;
class MLayout;
class MLinearLayoutPolicy;
class MNavigationBar;
class MToolBar;
class QGraphicsWidget;
class LauncherPage;
class SwipeLauncher;

// sizeof 0x28
class SwipeLauncherView : public MWidgetView
{
    Q_OBJECT
    M_VIEW(SwipeLauncherModel, SwipeLauncherStyle)

public:
    SwipeLauncherView(SwipeLauncher *controller);
    virtual ~SwipeLauncherView();
    virtual void setGeometry(const QRectF &rect);

signals:
    void stopPagedPanningRequested();

public slots:
    void retranslateEditModeActions();
    void setButtonStyleDependingOnLanguage();

private slots:
    void playEditModeEnterFeedback();

protected:
    virtual void updateData(const QList<const char *> &modifications);
    virtual void applyStyle();

private:
    void updateLayoutFromModel();
    void removePageFromLayout(LauncherPage *page);
    void setEditModeEnabled(bool enabled);
    void createEditModeNavigationBar();
    MToolBar *createEditModeToolBar(QGraphicsWidget *parent);
    void updatePageMaximumHeight();

    MLayout *layout;                          // 0xc
    MLinearLayoutPolicy *layoutPolicy;        // 0x10
    SwipeLauncher *controller;                // 0x14
    MAction *doneAction;                      // 0x18
    MAction *newFolderAction;                 // 0x1c
    MNavigationBar *editModeNavigationBar;    // 0x20
    ItemTransformAnchor *navigationBarAnchor; // 0x24
};

#endif /* SWIPELAUNCHERVIEW_H_ */
