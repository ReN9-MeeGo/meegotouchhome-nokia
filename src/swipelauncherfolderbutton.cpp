#include "swipelauncherfolderbutton.h"
#include "swipelauncher.h"
#include <QFile>
#include <MWidgetCreator>
M_REGISTER_WIDGET(SwipeLauncherFolderButton)

void SwipeLauncherFolderButton::updateRemovability()
{
    bool isLocal = model()->desktopEntry()->fileName().startsWith(SwipeLauncher::localApplicationsPath());
    bool hasButtons = !model()->folderPage().isNull() && model()->folderPage()->model()->launcherButtons().count() > 0;
    model()->setRemovable(isLocal && model()->desktopEntry()->type() == "Directory" && !hasButtons);
}

void SwipeLauncherFolderButton::uninstall()
{
    if (model()->removable()) {
        setState(LauncherButtonModel::Uninstall);
        QFile::remove(model()->desktopEntry()->fileName());
    }
}

SwipeLauncherFolderButton::SwipeLauncherFolderButton(const QSharedPointer<MDesktopEntry> &entry, MWidget *parent, LauncherButtonModel *model) :
    SwipeLauncherButton(entry, parent, model)
{
    if (entry->name().isEmpty()) {
        setText(qtTrId("qtn_home_launcher_folder_default_name"));
    }
}

SwipeLauncherFolderButton::~SwipeLauncherFolderButton()
{
}

void SwipeLauncherFolderButton::updateData(const QList<const char *> &modifications)
{
    SwipeLauncherButton::updateData(modifications);

    const char *member;
    foreach (member, modifications) {
        if (member == SwipeLauncherFolderButtonModel::Text) {
            if (folderName().isEmpty()) {
                setText(qtTrId("qtn_home_launcher_folder_default_name"));
            }
        }
    }
}

void SwipeLauncherFolderButton::setFolderPage(const QSharedPointer<LauncherPage> &page)
{
    if (!model()->folderPage().isNull()) {
        disconnect(model()->folderPage().data(), SIGNAL(buttonListChanged()), this, SLOT(updateRemovability()));
    }
    model()->setFolderPage(page);
    updateRemovability();
    if (page) {
        connect(page.data(), SIGNAL(buttonListChanged()), this, SLOT(updateRemovability()), Qt::UniqueConnection);
    }
}

QSharedPointer<LauncherPage> SwipeLauncherFolderButton::folderPage()
{
    return model()->folderPage();
}

void SwipeLauncherFolderButton::launch()
{
    if (buttonState() != LauncherButtonModel::Uninstall && buttonState() != LauncherButtonModel::Closing &&
        editMode() != SwipeLauncherButtonModel::EditModeReorder && editMode() != SwipeLauncherButtonModel::EditModeBeingDragged) {
        enableLaunchingState();
        emit openFolderFromButtonRequested(this);
        disableLaunchingState();
    }
}

void SwipeLauncherFolderButton::mousePressEvent(QGraphicsSceneMouseEvent *event)
{
    LauncherButton::mousePressEvent(event);
}

QString SwipeLauncherFolderButton::folderName() const
{
    return model()->desktopEntry()->name();
}
