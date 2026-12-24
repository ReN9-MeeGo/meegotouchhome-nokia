#ifndef SWIPELAUNCHERBUTTON_H_
#define SWIPELAUNCHERBUTTON_H_

#include <QSharedPointer>
#include <launcherbutton.h>
#include "swipelauncherbuttonmodel.h"

// sizeof 0x4c
class SwipeLauncherButton : public LauncherButton
{
    Q_OBJECT
    M_CONTROLLER(SwipeLauncherButton)

public:
    SwipeLauncherButton(const QSharedPointer<MDesktopEntry> &entry = QSharedPointer<MDesktopEntry>(NULL), MWidget *parent = NULL,
                        LauncherButtonModel *model = new SwipeLauncherButtonModel);
    virtual ~SwipeLauncherButton();
    virtual void setGeometry(const QRectF &rect);
    virtual void setState(LauncherButtonModel::State state);

signals:
    void closed();
    void openFolderFromButtonRequested(LauncherButton *button);
    void transformedPositionChanged();

public slots:
    virtual void updateRemovability();
    virtual void uninstall();

protected:
    virtual QVariant itemChange(GraphicsItemChange change, const QVariant &value);
    virtual void updateData(const QList<const char *> &modifications);
    virtual void mousePressEvent(QGraphicsSceneMouseEvent *event);

private:
    bool transformNotificationEnabled;               // 0x40
    LauncherButtonModel::State stateBeforeUninstall; // 0x44
    QGraphicsItem *transformRoot;                    // 0x48
};

#endif /* SWIPELAUNCHERBUTTON_H_ */
