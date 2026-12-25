#ifndef SWIPELAUNCHERFOLDERBUTTON_H_
#define SWIPELAUNCHERFOLDERBUTTON_H_

#include "swipelauncherbutton.h"
#include "swipelauncherfolderbuttonmodel.h"

// sizeof 0x4c
class SwipeLauncherFolderButton : public SwipeLauncherButton
{
    Q_OBJECT
    M_CONTROLLER(SwipeLauncherFolderButton)

public:
    SwipeLauncherFolderButton(const QSharedPointer<MDesktopEntry> &entry = QSharedPointer<MDesktopEntry>(NULL), MWidget *parent = NULL,
                              LauncherButtonModel *model = new SwipeLauncherFolderButtonModel);
    virtual ~SwipeLauncherFolderButton();
    void setFolderPage(const QSharedPointer<LauncherPage> &page);
    QSharedPointer<LauncherPage> folderPage();
    QString folderName() const;

public slots:
    virtual void updateRemovability();
    virtual void uninstall();

protected slots:
    virtual void launch();
    virtual void updateData(const QList<const char *> &modifications);

protected:
    virtual void mousePressEvent(QGraphicsSceneMouseEvent *event);
};

#endif /* SWIPELAUNCHERFOLDERBUTTON_H_ */
