// swipelauncher.h pulls in X11, whose macros break the Qt headers
#include <MDesktopEntry>
#include <QApplication>
#include <QDir>
#include <QFile>
#include <QGraphicsScene>
#include <QSet>
#include <QTextStream>
#include <QX11Info>
#include "swipelauncherbutton.h"
#include "swipelauncherfolderbutton.h"
#include "swipelauncherpage.h"
#include "swipelauncher.h"
#include "homewindowmonitor.h"
#include <X11/Xutil.h>

// The window that the package installer shows
static const QString INSTALL_UI_NAME = "installui";
static const QString INSTALL_UI_CLASS = "Installui";

void SwipeLauncher::removeEmptyPages(QList<QSharedPointer<LauncherPage> > &pages)
{
    // Folders refer to pages by index, so clear the page but keep its place
    for (int i = 0; i < pages.count(); i++) {
        QSharedPointer<LauncherPage> page = pages.at(i);
        if (!page.isNull() && page->model()->launcherButtons().isEmpty()) {
            pages.replace(i, QSharedPointer<LauncherPage>());
        }
    }
}

void SwipeLauncher::updatePagesFromDataStore()
{
    Launcher::updatePagesFromDataStore();

    if (model()->launcherPages().count() > 0 && !model()->launcherPages().at(0).isNull()) {
        foreach (const QSharedPointer<LauncherButton> &button, model()->launcherPages().at(0)->model()->launcherButtons()) {
            SwipeLauncherFolderButton *folderButton = dynamic_cast<SwipeLauncherFolderButton *>(button.data());
            if (folderButton) {
                folderButton->setFolderPage(folderPage(folderButton->desktopEntry()));
            }
        }
        mainPage = model()->launcherPages().at(0).staticCast<SwipeLauncherPage>();
    } else {
        mainPage = createLauncherPage().staticCast<SwipeLauncherPage>();
        QList<QSharedPointer<LauncherPage> > pages = model()->launcherPages();
        pages.replace(0, mainPage);
        model()->setLauncherPages(pages);
    }

    mainPage->takeFolderContainer();
    connect(this, SIGNAL(resetPositionRequested()), mainPage.data(), SLOT(resetViewportPosition()));
}

void SwipeLauncher::addButtonToPage(QSharedPointer<LauncherButton> button, const QString &directoryEntry)
{
    QSharedPointer<LauncherPage> page;
    SwipeLauncherButton *launcherButton = static_cast<SwipeLauncherButton *>(button.data());
    if (model()->editModeEnabled()) {
        launcherButton->setEditMode(SwipeLauncherButtonModel::EditModeEnabled);
    } else {
        launcherButton->setEditMode(SwipeLauncherButtonModel::EditModeDisabled);
    }

    if (!directoryEntry.isEmpty()) {
        page = folderPage(directoryEntry);
        if (!page->scene()) {
            page->setParentItem(this);
            page->setVisible(false);
        }
        if (!mainPage.isNull()) {
            SwipeLauncherFolderButton *folderButton = dynamic_cast<SwipeLauncherFolderButton *>(mainPage->button(directoryEntry).data());
            if (folderButton && folderButton->folderPage().isNull()) {
                folderButton->setFolderPage(page);
            }
        }
    } else {
        page = mainPage;
    }

    if (!page.isNull()) {
        page->appendButton(button);
        updateButtonPlacementsOnPage(page.data());
    }
}

void SwipeLauncher::openFolderFromButton(LauncherButton *button)
{
    SwipeLauncherFolderButton *folderButton = dynamic_cast<SwipeLauncherFolderButton *>(button);
    if (folderButton) {
        QString directoryEntry = folderButton->desktopEntry();
        if (folderPages.contains(directoryEntry)) {
            QSharedPointer<LauncherPage> page = folderPage(directoryEntry);
            if (!page.isNull() && !mainPage.isNull()) {
                if (folderButton->folderPage().isNull()) {
                    folderButton->setFolderPage(page);
                }
                mainPage->openFolder(directoryEntry);
            }
        }
    }
}

QSharedPointer<LauncherPage> SwipeLauncher::folderPage(const QString &directoryEntry)
{
    QSharedPointer<LauncherPage> page(NULL);
    if (folderPages.contains(directoryEntry)) {
        QList<QSharedPointer<LauncherPage> > pages = model()->launcherPages();
        int pageIndex = folderPages[directoryEntry];
        while (pages.count() <= pageIndex) {
            pages.append(QSharedPointer<LauncherPage>(NULL));
        }
        if (pages[pageIndex].isNull()) {
            pages[pageIndex] = createLauncherPage();
            model()->setLauncherPages(pages);
        }
        page = pages[pageIndex];
    }
    return page;
}

QSharedPointer<LauncherPage> SwipeLauncher::pageForNewButton(QList<QSharedPointer<LauncherPage> > &pages)
{
    QSharedPointer<LauncherPage> page;
    if (!pages.isEmpty()) {
        page = pages.first();
    } else {
        page = createLauncherPage();
        pages.append(page);
        model()->setLauncherPages(pages);
    }
    return page;
}

void SwipeLauncher::addButtonToMainPage(QSharedPointer<LauncherButton> button)
{
    QSharedPointer<LauncherPage> page = model()->launcherPages().at(0);
    if (!page.isNull()) {
        button.staticCast<SwipeLauncherButton>()->setVisualMode(SwipeLauncherButtonModel::Background);
        button.staticCast<SwipeLauncherButton>()->setEditMode(SwipeLauncherButtonModel::EditModeEnabled);

        // A button that leaves a folder goes next to the button of the folder
        int position = -1;
        SwipeLauncherPage *senderPage = dynamic_cast<SwipeLauncherPage *>(sender());
        if (senderPage) {
            int pageIndex = 0;
            foreach (const QSharedPointer<LauncherPage> &launcherPage, model()->launcherPages()) {
                if (!launcherPage.isNull() && launcherPage == senderPage) {
                    break;
                }
                pageIndex++;
            }
            position = page->launcherButtonPosition(folderPages.key(pageIndex));
        }

        if (position >= 0) {
            page->insertButton(button, position + 1);
        } else {
            page->appendButton(button);
        }
        updateButtonPlacementsOnPage(page.data());
    }
}

void SwipeLauncher::removeClosedLauncherButton(const QString &desktopEntryPath)
{
    removeButtonPlacementFromStore(desktopEntryPath);
    updateButtonPlacementsOnPage(mainPage.data());

    if (folderPages.contains(desktopEntryPath)) {
        removeFolderPage(folderPages[desktopEntryPath]);
        folderPages.remove(desktopEntryPath);
    }
}

void SwipeLauncher::removeFolderPage(int pageIndex)
{
    QList<QSharedPointer<LauncherPage> > pages = model()->launcherPages();
    if (pageIndex > 0 && pageIndex < pages.count()) {
        pages[pageIndex] = QSharedPointer<LauncherPage>();
    }
    model()->setLauncherPages(pages);
}

void SwipeLauncher::enableEditMode(bool longTapOnTopOfButton)
{
    if (!model()->editModeEnabled()) {
        QSet<Atom> ignoredTypes = QSet<Atom>() << WindowInfo::NotificationAtom;
        if (HomeWindowMonitor::instance()->isHomeWindowOnTop(ignoredTypes)) {
            if (!longTapOnTopOfButton) {
                emit editModeEnteredOutsideButton();
            }
            model()->setEditModeEnabled(true);
            setPagesEditModeEnabled(true);
        } else {
            disableEditMode();
        }
    }
}

void SwipeLauncher::windowOnTopOfOwnWindow(WindowInfo windowInfo)
{
    XClassHint classHint;
    Status status = XGetClassHint(QX11Info::display(), windowInfo.window(), &classHint);
    QString windowName;
    QString windowClass;
    if (status) {
        windowName = QString(classHint.res_name);
        windowClass = QString(classHint.res_class);
        XFree(classHint.res_name);
        XFree(classHint.res_class);
    }

    QSet<Atom> ignoredTypes = QSet<Atom>() << WindowInfo::NotificationAtom << WindowInfo::InputWindowAtom;
    if (!windowInfo.types().toSet().subtract(ignoredTypes).isEmpty() && windowName != INSTALL_UI_NAME && windowClass != INSTALL_UI_CLASS) {
        if (model()->editModeEnabled()) {
            disableEditMode();
        }
        mainPage->closeFolder();
    }
}

void SwipeLauncher::setVisible(bool visible)
{
    MWidgetController::setVisible(visible);
    if (!visible) {
        if (!mainPage.isNull()) {
            mainPage->closeFolder();
        }
        if (model()->editModeEnabled()) {
            disableEditMode();
        }
    }
}

void SwipeLauncher::disableEditMode()
{
    if (model()->editModeEnabled()) {
        model()->setEditModeEnabled(false);
        setPagesEditModeEnabled(false);
    }
}

void SwipeLauncher::setPagesEditModeEnabled(bool enabled)
{
    foreach (const QSharedPointer<LauncherPage> &page, model()->launcherPages()) {
        if (!page.isNull()) {
            static_cast<SwipeLauncherPage *>(page.data())->setEditModeEnabled(enabled);
        }
    }
}

void SwipeLauncher::removeLauncherButton(const QString &desktopEntryPath)
{
    foreach (const QSharedPointer<LauncherPage> &page, model()->launcherPages()) {
        if (!page.isNull() && static_cast<SwipeLauncherPage *>(page.data())->finishDragOf(desktopEntryPath)) {
            break;
        }
    }
    Launcher::removeLauncherButton(desktopEntryPath);
}

void SwipeLauncher::setButtonStyleName(const QString &stylename)
{
    if (buttonStyleName != stylename) {
        foreach (const QSharedPointer<LauncherPage> &page, model()->launcherPages()) {
            foreach (QSharedPointer<LauncherButton> button, page->model()->launcherButtons()) {
                button->setStyleName(stylename);
            }
        }
        buttonStyleName = stylename;
    }
}

void SwipeLauncher::startDragOnMainPage(QSharedPointer<LauncherButton> button)
{
    mainPage->startDrag(button);
    mainPage->closeFolder();
    if (QApplication::mouseButtons() == Qt::NoButton) {
        mainPage->finishDrag();
    }
}

SwipeLauncher::~SwipeLauncher()
{
}

void SwipeLauncher::createNewFolder()
{
    mainPage->closeFolder();

    // Take the first free page index. Index 0 is the main page.
    int pageIndex = 1;
    QList<int> usedIndices = folderPages.values();
    if (usedIndices.count() > 0) {
        qSort(usedIndices);
        if (usedIndices.last() == usedIndices.count()) {
            pageIndex = usedIndices.last() + 1;
        } else {
            for (int i = 0; i < usedIndices.count(); i++) {
                if (usedIndices[i] > pageIndex) {
                    break;
                }
                pageIndex++;
            }
        }
    }

    QString folderName;
    QString directoryEntry = createDirectoryEntry(pageIndex, folderName);
    folderPages.insert(directoryEntry, pageIndex);
}

void SwipeLauncher::updateDirectoryEntry(const QSharedPointer<LauncherPage> &page, const QString &newFolderName)
{
    if (!page.isNull()) {
        int pageIndex = model()->launcherPages().indexOf(page);
        if (pageIndex > 0) {
            createDirectoryEntry(pageIndex, newFolderName);
        }
    }
}

QString SwipeLauncher::createDirectoryEntry(int pageIndex, const QString &folderName)
{
    QString path = QString(localApplicationsPath() + "folder%1.directory").arg(pageIndex);
    QFile file(path);
    if (file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        QTextStream stream(&file);
        stream << QString("[Desktop Entry]\nType=Directory\nName=%1\nX-MeeGo-Folder-Index=%2\nIcon=icon-l-default-application\nOnlyShowIn=X-MeeGo;").arg(folderName).arg(pageIndex);
    }
    file.close();
    return path;
}

QString SwipeLauncher::localApplicationsPath()
{
    return QDir::homePath() + "/.local/share/applications/";
}

QSharedPointer<LauncherButton> SwipeLauncher::createLauncherButton(const QSharedPointer<MDesktopEntry> &desktopEntry)
{
    SwipeLauncherButton *button;
    if (desktopEntry->type() == "Directory") {
        int pageIndex = desktopEntry->value("Desktop Entry/X-MeeGo-Folder-Index").toInt();
        folderPages[desktopEntry->fileName()] = pageIndex;
        button = new SwipeLauncherFolderButton(desktopEntry);
    } else {
        button = new SwipeLauncherButton(desktopEntry);
    }
    button->updateRemovability();
    button->setObjectName("LauncherButton");
    if (!buttonStyleName.isEmpty()) {
        button->setStyleName(buttonStyleName);
    }
    if (model()->editModeEnabled()) {
        button->setEditMode(SwipeLauncherButtonModel::EditModeEnabled);
    }
    connect(button, SIGNAL(clicked()), this, SIGNAL(launcherButtonClicked()));
    connect(button, SIGNAL(openFolderFromButtonRequested(LauncherButton *)), this, SLOT(openFolderFromButton(LauncherButton *)));
    return QSharedPointer<LauncherButton>(button);
}

QSharedPointer<LauncherPage> SwipeLauncher::createLauncherPage()
{
    SwipeLauncherPage *page = new SwipeLauncherPage;
    connect(page, SIGNAL(buttonMoved(LauncherPage*)), this, SLOT(updateButtonPlacementsOnPage(LauncherPage*)));
    connect(this, SIGNAL(focusToButtonRequested(const QString&)), page, SIGNAL(focusToButtonRequested(const QString&)));
    page->setObjectName("LauncherPage");
    page->setEditModeEnabled(model()->editModeEnabled());
    connect(page, SIGNAL(buttonDroppedToFolder(QSharedPointer<LauncherButton>, const QString&)), this, SLOT(addButtonToPage(QSharedPointer<LauncherButton>, const QString&)));
    connect(page, SIGNAL(folderNameChanged(const QSharedPointer<LauncherPage> &, const QString &)), this, SLOT(updateDirectoryEntry(const QSharedPointer<LauncherPage> &, const QString &)));
    connect(page, SIGNAL(tapAndHoldGestureFinished(bool)), this, SLOT(enableEditMode(bool)));
    connect(page, SIGNAL(buttonDroppedOutOfFolder(QSharedPointer<LauncherButton>)), this, SLOT(addButtonToMainPage(QSharedPointer<LauncherButton>)));
    connect(page, SIGNAL(buttonClosed(QString)), this, SLOT(removeClosedLauncherButton(QString)));
    connect(page, SIGNAL(buttonDraggedOutOfFolder(QSharedPointer<LauncherButton>)), this, SLOT(startDragOnMainPage(QSharedPointer<LauncherButton>)), Qt::QueuedConnection);
    connect(page, SIGNAL(tapGestureOnPage()), this, SLOT(disableEditMode()));

    QSharedPointer<LauncherPage> launcherPage(page);
    setMaximumPageSizeIfNecessary(launcherPage);
    return launcherPage;
}

SwipeLauncher::SwipeLauncher(QGraphicsItem *parent) :
    Launcher(parent, new SwipeLauncherModel)
{
    connect(HomeWindowMonitor::instance(), SIGNAL(anyWindowOnTopOfOwnWindow(WindowInfo)), this, SLOT(windowOnTopOfOwnWindow(WindowInfo)), Qt::UniqueConnection);
    qRegisterMetaType<QSharedPointer<LauncherButton> >("QSharedPointer<LauncherButton>");
}

void SwipeLauncher::setPositionIndicatorVisible(bool visible)
{
    mainPage->setPositionIndicatorVisible(visible);
}

void SwipeLauncher::resetPosition()
{
    emit resetPositionRequested();
}

void SwipeLauncher::retranslateUi()
{
    emit retranslateRequested();
}
