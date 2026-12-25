#ifndef SWIPELAUNCHER_H_
#define SWIPELAUNCHER_H_

#include <QMap>
#include <QSharedPointer>
#include <launcher.h>
#include <windowinfo.h>
#include "swipelaunchermodel.h"
#include "swipepage.h"

class SwipeLauncherPage;

// sizeof 0x44
class SwipeLauncher : public Launcher, public SwipePage
{
    Q_OBJECT
    M_CONTROLLER(SwipeLauncher)

public:
    SwipeLauncher(QGraphicsItem *parent = NULL);
    virtual ~SwipeLauncher();
    static QString localApplicationsPath();
    virtual void setVisible(bool visible);
    virtual void setPositionIndicatorVisible(bool visible);
    virtual void resetPosition();
    virtual QSharedPointer<LauncherPage> pageForNewButton(QList<QSharedPointer<LauncherPage> > &pages);
    virtual void removeEmptyPages(QList<QSharedPointer<LauncherPage> > &pages);

signals:
    void resetPositionRequested();
    void retranslateRequested();
    void editModeEnteredOutsideButton();

public slots:
    void enableEditMode(bool longTapOnTopOfButton);
    void disableEditMode();
    void createNewFolder();
    void windowOnTopOfOwnWindow(WindowInfo windowInfo);
    virtual void removeLauncherButton(const QString &desktopEntryPath);
    void setButtonStyleName(const QString &stylename);
    void addButtonToPage(QSharedPointer<LauncherButton> button, const QString &directoryEntry = QString());
    void updateDirectoryEntry(const QSharedPointer<LauncherPage> &page, const QString &newFolderName);
    void addButtonToMainPage(QSharedPointer<LauncherButton> button);
    void startDragOnMainPage(QSharedPointer<LauncherButton> button);
    void removeClosedLauncherButton(const QString &desktopEntryPath);

protected slots:
    virtual void updatePagesFromDataStore();

private slots:
    void openFolderFromButton(LauncherButton *button);

protected:
    virtual void retranslateUi();
    virtual QSharedPointer<LauncherButton> createLauncherButton(const QSharedPointer<MDesktopEntry> &desktopEntry);
    virtual QSharedPointer<LauncherPage> createLauncherPage();

private:
    // guess: the names of these four
    QSharedPointer<LauncherPage> folderPage(const QString &directoryEntry);
    void removeFolderPage(int pageIndex);
    void setPagesEditModeEnabled(bool enabled);
    QString createDirectoryEntry(int pageIndex, const QString &folderName);

    QString buttonStyleName;                    // 0x34
    QMap<QString, int> folderPages;             // 0x38, directory entry to page index
    QSharedPointer<SwipeLauncherPage> mainPage; // 0x3c
};

#endif /* SWIPELAUNCHER_H_ */
