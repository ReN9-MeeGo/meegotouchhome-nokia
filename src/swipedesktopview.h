#ifndef SWIPEDESKTOPVIEW_H_
#define SWIPEDESKTOPVIEW_H_

#include <MWidgetView>
#include <MGConfItem>
#include <QList>
#include <desktopmodel.h>
#include <mdesktopbackgroundextensioninterface.h>
#include <xeventlistener.h>
#include "swipedesktopstyle.h"

class Desktop;
class MApplicationExtensionArea;
class MApplicationExtensionInterface;
class MOverlay;
class QGraphicsView;
class PagedViewport;
class QDBusInterface;
class QuickLaunchBar;
class LauncherDataStore;
class ApplicationPackageMonitor;
class SwipeEvents;
class SwipeLauncher;
class SwipePage;
class SwipeSwitcher;

// sizeof 0x54
class SwipeDesktopView : public MWidgetView, public MDesktopInterface, public XEventListener
{
    Q_OBJECT
    M_VIEW(DesktopModel, SwipeDesktopStyle)

public:
    SwipeDesktopView(Desktop *controller);
    virtual ~SwipeDesktopView();
    virtual void update();
    virtual M::OrientationAngle orientationAngle();

private slots:
    void addExtension(MApplicationExtensionInterface *extension);
    void removeExtension(MApplicationExtensionInterface *extension);
    void setViewProperty(int page);
    void showPageAndHideOtherPages(int page);
    void showAndHidePagesBasedOnPanning(bool panning);
    void showLauncherButton(const QString &);
    void enablePagedPanning();
    void disablePagedPanning();
    void showQuickLaunchBarWindow();
    void unlockScreen();
    void createLauncherDataStoreAndPackageMonitor();
    void destroyLauncherDataStoreAndPackageMonitor();

protected:
    virtual void drawBackground(QPainter *painter, const QStyleOptionGraphicsItem *option) const;
    virtual void applyStyle();
    virtual bool handleXEvent(const XEvent &event);

private:
    void showPage(int page);

    Desktop *controller;                       // 0x14
    QList<SwipePage *> pages;                  // 0x18
    PagedViewport *pagedViewport;              // 0x1c
    LauncherDataStore *launcherDataStore;      // 0x20
    ApplicationPackageMonitor *packageMonitor; // 0x24
    QGraphicsView *quickLaunchBarWindow;        // 0x28
    QuickLaunchBar *quickLaunchBar;            // 0x2c
    SwipeEvents *events;                       // 0x30
    SwipeLauncher *launcher;                   // 0x34
    SwipeSwitcher *switcher;                   // 0x38
    MOverlay *gradientOverlay;                 // 0x3c
    MApplicationExtensionArea *extensionArea;  // 0x40
    QList<MDesktopBackgroundExtensionInterface *> backgroundExtensions; // 0x44
    Atom desktopViewAtom;                      // 0x48
    QDBusInterface *mceInterface;              // 0x4c
    bool pagesPanning;                         // 0x50
};

#endif /* SWIPEDESKTOPVIEW_H_ */
