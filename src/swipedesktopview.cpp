#include <QColormap>
#include <QDBusConnection>
#include <QDBusInterface>
#include <QDBusMessage>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QGraphicsLinearLayout>
#include <QGraphicsScene>
#include <QGraphicsView>
#include <QTimer>
#include <QUrl>
#include <MApplication>
#include <MApplicationExtensionArea>
#include <MDeviceProfile>
#include <MOverlay>
#include <MPhysics2DPanning>
#include <MPositionIndicator>
#include <MSceneManager>
#include <MTheme>
#include <MViewCreator>
#include <climits>
#include <mce/dbus-names.h>
#include "swipedesktopview.h"
#include "desktop.h"
#include "swipeevents.h"
#include "swipelauncher.h"
#include "swipeswitcher.h"
#include "swipepage.h"
#include "backupservice.h"
#include "backupserviceadaptor.h"
#include "applicationpackagemonitor.h"
#include "homefiledatastore.h"
#include "launcherdatastore.h"
#include "mainwindow.h"
#include "pagedviewport.h"
#include "panningwatcher.h"
#include "quicklaunchbar.h"
#include "x11wrapper.h"
#include <QX11Info>

// Values of the _MEEGOTOUCH_DESKTOP_VIEW property and the matching pages
static QMap<long, uint> pageForDesktopView;

static const QString MCE_SERVICE_NAME = MCE_SERVICE;
static const QString MCE_REQUEST_PATH_NAME = MCE_REQUEST_PATH;
static const QString MCE_REQUEST_INTERFACE_NAME = MCE_REQUEST_IF;
static const QString BACKUP_SERVICE_NAME = "com.nokia.home.Backup";
static const QString BACKUP_OBJECT_PATH = "/backup";

M_REGISTER_VIEW_NEW(SwipeDesktopView, Desktop)

SwipeDesktopView::SwipeDesktopView(Desktop *desktop) :
    MWidgetView(desktop),
    controller(desktop),
    pagedViewport(new PagedViewport),
    launcherDataStore(NULL),
    packageMonitor(NULL),
    quickLaunchBarWindow(NULL),
    quickLaunchBar(NULL),
    events(new SwipeEvents),
    launcher(new SwipeLauncher),
    switcher(new SwipeSwitcher),
    gradientOverlay(new MOverlay),
    extensionArea(new MApplicationExtensionArea("com.meego.core.MDesktopBackgroundExtensionInterface/1.0")),
    mceInterface(NULL),
    pagesPanning(false)
{
    QGraphicsLinearLayout *mainLayout = new QGraphicsLinearLayout(Qt::Vertical);
    mainLayout->setContentsMargins(0, 30, 0, 0);
    mainLayout->setSpacing(0);
    mainLayout->addItem(pagedViewport);
    desktop->setLayout(mainLayout);

    MWidget *pagesWidget = new MWidget;
    QGraphicsLinearLayout *pagesLayout = new QGraphicsLinearLayout(Qt::Horizontal);
    pagesLayout->setContentsMargins(0, 0, 1, 0);
    pagesLayout->setSpacing(1);
    pagesLayout->addItem(events);
    pagesLayout->addItem(launcher);
    pagesLayout->addItem(switcher);
    pagesWidget->setLayout(pagesLayout);

    pagedViewport->setPageSpacing(1);
    pagedViewport->setWidget(pagesWidget);
    pagedViewport->setLayoutDirection(Qt::LeftToRight);
    pagedViewport->positionIndicator()->setEnabled(false);
    pagedViewport->positionIndicator()->setObjectName("DesktopPageIndicator");
    pagedViewport->setObjectName("DesktopPagedViewport");
    pagedViewport->setPanDirection(Qt::Horizontal);
    pagedViewport->updatePageCount(3);
    pagedViewport->setPageWrapMode(true);
    connect(pagedViewport, SIGNAL(pageChanged(int)), this, SLOT(setViewProperty(int)));
    connect(pagedViewport, SIGNAL(pageIsPanning(bool)), this, SLOT(showAndHidePagesBasedOnPanning(bool)));

    PanningWatcher *panningWatcher = new PanningWatcher(*pagedViewport, this);
    connect(panningWatcher, SIGNAL(panningStateChanged(bool)), qApp, SLOT(applyPanningState(bool)));

    switcher->setObjectName("OverviewSwitcher");
    launcher->setMaximumPageSize(INT_MAX);

    createLauncherDataStoreAndPackageMonitor();

    MWidgetController *gradient = new MWidgetController;
    gradient->setView(new MWidgetView(gradient));
    gradient->setObjectName("Gradient");
    QGraphicsLinearLayout *gradientLayout = new QGraphicsLinearLayout;
    gradientLayout->setContentsMargins(0, 0, 0, 0);
    gradientLayout->addItem(gradient);
    gradientOverlay->setLayout(gradientLayout);
    gradientOverlay->setObjectName("GradientOverlay");
    MainWindow::instance()->sceneManager()->appearSceneWindowNow(gradientOverlay);

    connect(extensionArea, SIGNAL(extensionInstantiated(MApplicationExtensionInterface*)),
            this, SLOT(addExtension(MApplicationExtensionInterface*)));
    connect(extensionArea, SIGNAL(extensionRemoved(MApplicationExtensionInterface*)),
            this, SLOT(removeExtension(MApplicationExtensionInterface*)));
    extensionArea->setInProcessFilter(QRegExp("/meegotouchhome-background.desktop$"));
    extensionArea->setOutOfProcessFilter(QRegExp("$^"));
    extensionArea->init();

    desktopViewAtom = X11Wrapper::XInternAtom(QX11Info::display(), "_MEEGOTOUCH_DESKTOP_VIEW", False);
    if (pageForDesktopView.isEmpty()) {
        pageForDesktopView.insert(0, 2);
        pageForDesktopView.insert(1, 1);
        pageForDesktopView.insert(2, 0);
    }

    pages.append(events);
    pages.append(launcher);
    pages.append(switcher);
    showPage(1);

    connect(qApp, SIGNAL(stopPagedPanningRequested()), pagedViewport, SLOT(stopPanning()));
    connect(qApp, SIGNAL(focusToLauncherAppRequested(const QString &)), this, SLOT(showLauncherButton(const QString &)));

    BackupService *backupService = new BackupService(this);
    QDBusConnection::sessionBus().registerService(BACKUP_SERVICE_NAME);
    QDBusConnection::sessionBus().registerObject(BACKUP_OBJECT_PATH, backupService);
    new BackupServiceAdaptor(backupService);
    connect(backupService, SIGNAL(backupOperationStarted()), this, SLOT(destroyLauncherDataStoreAndPackageMonitor()));
    connect(backupService, SIGNAL(backupOperationFinished()), this, SLOT(createLauncherDataStoreAndPackageMonitor()));
}

void SwipeDesktopView::createLauncherDataStoreAndPackageMonitor()
{
    QString configPath = QDir::homePath() + "/.config/meegotouchhome-nokia";
    if (!QDir::root().exists(configPath)) {
        QDir::root().mkpath(configPath);
    }

    QString applicationsPath = QDir::homePath() + "/.local/share/applications";
    if (!QDir::root().exists(applicationsPath)) {
        QDir::root().mkpath(applicationsPath);
    }

    // Install the default desktop entries that the user does not have yet
    foreach (const QFileInfo &fileInfo, QDir("/etc/xdg/meegotouchhome-nokia/applications").entryInfoList()) {
        QString targetPath = applicationsPath + "/" + fileInfo.fileName();
        if (!QFile::exists(targetPath)) {
            if (fileInfo.isSymLink()) {
                QFile::link(fileInfo.readLink(), targetPath);
            } else {
                QFile::copy(fileInfo.absoluteFilePath(), targetPath);
            }
        }
    }

    QString dataStoreFileName = QDir::homePath() + "/.config/meegotouchhome-nokia/launcherbuttons.data";
    QFile dataStoreFile(dataStoreFileName);
    if (dataStoreFile.exists() && dataStoreFile.size() == 0) {
        dataStoreFile.remove();
    }

    if (!QFile::exists(dataStoreFileName)) {
        // Copy the default datastore only if it exists
        QString defaultDataStoreFileName = "/etc/xdg/meegotouchhome-nokia/launcherbuttons.data";
        if (QFile::exists(defaultDataStoreFileName)) {
            QFile::copy(defaultDataStoreFileName, dataStoreFileName);
        }
    }

    if (launcherDataStore == NULL) {
        launcherDataStore = new LauncherDataStore(new HomeFileDataStore(dataStoreFileName),
                                                  QStringList() << "/usr/share/applications/" << SwipeLauncher::localApplicationsPath());
    }

    if (packageMonitor == NULL) {
        packageMonitor = new ApplicationPackageMonitor;
    }

    if (launcher != NULL) {
        launcher->setApplicationPackageMonitor(packageMonitor);
        launcher->setLauncherDataStore(launcherDataStore);
    }

    if (quickLaunchBar != NULL) {
        quickLaunchBar->setLauncherDataStore(launcherDataStore);
        quickLaunchBar->setApplicationPackageMonitor(packageMonitor);
    }
}

void SwipeDesktopView::showAndHidePagesBasedOnPanning(bool panning)
{
    if (pagesPanning != panning) {
        if (panning) {
            foreach (SwipePage *page, pages) {
                page->setVisible(true);
                page->setPositionIndicatorVisible(false);
            }
        } else {
            showPageAndHideOtherPages(pagedViewport->currentPage());
        }
        pagesPanning = panning;
    }
}

bool SwipeDesktopView::handleXEvent(const XEvent &event)
{
    if (event.type == ClientMessage && event.xclient.message_type == desktopViewAtom) {
        showPage(pageForDesktopView.value(event.xclient.data.l[0]));
        return true;
    }
    return false;
}

void SwipeDesktopView::showPage(int page)
{
    pagedViewport->setPage(page);
    showPageAndHideOtherPages(page);
}

void SwipeDesktopView::showPageAndHideOtherPages(int page)
{
    QMap<int, bool> pageVisibility;
    pageVisibility.insert(0, false);
    pageVisibility.insert(1, false);
    pageVisibility.insert(2, false);
    pageVisibility.insert(page, true);

    foreach (int index, pageVisibility.keys()) {
        bool visible = pageVisibility.value(index);
        pages.at(index)->setVisible(visible);
        pages.at(index)->setPositionIndicatorVisible(visible);
        if (!visible) {
            pages.at(index)->resetPosition();
        }
    }
}

void SwipeDesktopView::showLauncherButton(const QString &desktopEntryPath)
{
    switcher->disableEditMode();

    bool buttonFound = desktopEntryPath.isEmpty() || launcher->focusToButton(desktopEntryPath) >= 0;
    if (!buttonFound) {
        // The button may be missing because the desktop entry is new
        launcherDataStore->updateDesktopEntry(desktopEntryPath);
        buttonFound = launcher->focusToButton(desktopEntryPath) >= 0;
    }

    if (buttonFound) {
        showPage(1);
        MainWindow::instance()->activateWindow();
    }
}

void SwipeDesktopView::unlockScreen()
{
    if (mceInterface == NULL) {
        mceInterface = new QDBusInterface(MCE_SERVICE_NAME, MCE_REQUEST_PATH_NAME, MCE_REQUEST_INTERFACE_NAME,
                                          QDBusConnection::systemBus(), this);
    }
    mceInterface->call(QDBus::NoBlock, "tklock_callback", 1);
}

void SwipeDesktopView::applyStyle()
{
    MWidgetView::applyStyle();

    if (style()->quickLaunchBar()) {
        if (quickLaunchBarWindow == NULL) {
            quickLaunchBar = new QuickLaunchBar;
            quickLaunchBar->setLauncherDataStore(launcherDataStore);
            quickLaunchBar->setApplicationPackageMonitor(packageMonitor);
            connect(quickLaunchBar, SIGNAL(launcherButtonClicked()), this, SLOT(unlockScreen()));

            QGraphicsScene *scene = new QGraphicsScene;
            scene->addItem(quickLaunchBar);
            quickLaunchBarWindow = new QGraphicsView;
            quickLaunchBarWindow->setScene(scene);
            quickLaunchBarWindow->setAttribute(Qt::WA_X11NetWmWindowTypeDock);
            quickLaunchBarWindow->setWindowTitle("Quick Launch Bar");

            const MWidgetStyle *barStyle = static_cast<const MWidgetStyle *>(MTheme::style("QuickLaunchBarStyle"));
            quickLaunchBarWindow->setGeometry(MDeviceProfile::instance()->resolution().width() - barStyle->preferredSize().height(), 0,
                                              barStyle->preferredSize().height(), barStyle->preferredSize().width());
            MTheme::releaseStyle(barStyle);
            quickLaunchBarWindow->setFrameStyle(QFrame::NoFrame);
            quickLaunchBarWindow->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
            quickLaunchBarWindow->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
            quickLaunchBarWindow->setTransform(QTransform().rotate(-90));
            quickLaunchBarWindow->setBackgroundBrush(Qt::black);
            QTimer::singleShot(1000, this, SLOT(showQuickLaunchBarWindow()));
        }
    } else {
        delete quickLaunchBarWindow;
        quickLaunchBarWindow = NULL;
        quickLaunchBar = NULL;
    }
}

void SwipeDesktopView::addExtension(MApplicationExtensionInterface *extension)
{
    MDesktopBackgroundExtensionInterface *backgroundExtension = static_cast<MDesktopBackgroundExtensionInterface *>(extension);
    backgroundExtension->setDesktopInterface(*this);
    backgroundExtensions.append(backgroundExtension);
}

SwipeDesktopView::~SwipeDesktopView()
{
    delete extensionArea;
    delete launcherDataStore;
    delete packageMonitor;
    delete quickLaunchBarWindow;
}

void SwipeDesktopView::update()
{
    if (controller->isOnDisplay()) {
        MWidgetView::update();
    }
}

M::OrientationAngle SwipeDesktopView::orientationAngle()
{
    return MainWindow::instance()->sceneManager()->orientationAngle();
}

void SwipeDesktopView::removeExtension(MApplicationExtensionInterface *extension)
{
    MDesktopBackgroundExtensionInterface *backgroundExtension = static_cast<MDesktopBackgroundExtensionInterface *>(extension);
    backgroundExtensions.removeOne(backgroundExtension);
}

void SwipeDesktopView::destroyLauncherDataStoreAndPackageMonitor()
{
    if (launcher != NULL) {
        launcher->setLauncherDataStore(NULL);
        launcher->setApplicationPackageMonitor(NULL);
    }

    if (quickLaunchBar != NULL) {
        quickLaunchBar->setLauncherDataStore(NULL);
        quickLaunchBar->setApplicationPackageMonitor(NULL);
    }

    delete launcherDataStore;
    delete packageMonitor;
    launcherDataStore = NULL;
    packageMonitor = NULL;
}

void SwipeDesktopView::setViewProperty(int page)
{
    MainWindow *mainWindow = MainWindow::instance();
    if (mainWindow != NULL) {
        long desktopView = pageForDesktopView.key(page);
        X11Wrapper::XChangeProperty(QX11Info::display(), mainWindow->internalWinId(), desktopViewAtom, XA_CARDINAL, 32,
                                    PropModeReplace, (unsigned char *)&desktopView, 1);
    }
}

void SwipeDesktopView::drawBackground(QPainter *painter, const QStyleOptionGraphicsItem *) const
{
    foreach (MDesktopBackgroundExtensionInterface *backgroundExtension, backgroundExtensions) {
        backgroundExtension->drawBackground(painter, boundingRect());
    }
}

void SwipeDesktopView::enablePagedPanning()
{
    pagedViewport->physics()->setEnabled(true);
}

void SwipeDesktopView::disablePagedPanning()
{
    pagedViewport->physics()->setEnabled(false);
}

void SwipeDesktopView::showQuickLaunchBarWindow()
{
    quickLaunchBarWindow->show();
    XSetWindowBackground(QX11Info::display(), quickLaunchBarWindow->effectiveWinId(), QColormap::instance().pixel(Qt::black));
}
