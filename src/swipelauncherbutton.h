#ifndef SWIPELAUNCHERBUTTON_H_
#define SWIPELAUNCHERBUTTON_H_

#include <QSharedPointer>
#include <launcherbutton.h>
#include "swipelauncherbuttonmodel.h"

class MLabel;
class MWidgetView;

// sizeof 0x4c
class SwipeLauncherButton : public LauncherButton
{
    Q_OBJECT
    M_CONTROLLER(SwipeLauncherButton)

public:
    SwipeLauncherButton(const QSharedPointer<MDesktopEntry> &entry = QSharedPointer<MDesktopEntry>(NULL), MWidget *parent = NULL,
                        LauncherButtonModel *model = new SwipeLauncherButtonModel);
    virtual ~SwipeLauncherButton();
    void setEditMode(SwipeLauncherButtonModel::EditModeState editMode);
    SwipeLauncherButtonModel::EditModeState editMode();
    //! Moves the button from its page to the launcher, so that it can be dragged freely, and back
    void setDetached(bool detached);
    void cancelClosing();
    qreal labelHeight() const;
    MLabel *label() const;
    const MWidgetView *buttonView() const;
    void setVisualMode(SwipeLauncherButtonModel::VisualModeState visualMode);
    bool isBeingRemoved() const;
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
    bool detached;                                 // 0x40
    LauncherButtonModel::State stateBeforeClosing; // 0x44
    QGraphicsItem *originalParent;                 // 0x48
};

#endif /* SWIPELAUNCHERBUTTON_H_ */
