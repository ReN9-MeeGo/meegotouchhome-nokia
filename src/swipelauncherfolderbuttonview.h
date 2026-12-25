#ifndef SWIPELAUNCHERFOLDERBUTTONVIEW_H_
#define SWIPELAUNCHERFOLDERBUTTONVIEW_H_

#include "swipelauncherbuttonview.h"
#include "swipelauncherfolderbuttonmodel.h"
#include "swipelauncherfolderbuttonstyle.h"

class LauncherPage;
class SwipeLauncherFolderButton;

// sizeof 0x74
class SwipeLauncherFolderButtonView : public SwipeLauncherButtonView
{
    Q_OBJECT
    M_VIEW(SwipeLauncherFolderButtonModel, SwipeLauncherFolderButtonStyle)

public:
    SwipeLauncherFolderButtonView(SwipeLauncherFolderButton *controller);
    virtual ~SwipeLauncherFolderButtonView();

protected:
    virtual void updateData(const QList<const char *> &modifications);
    virtual void setupModel();
    virtual void applyStyle();
    virtual void drawIcon(QPainter *painter, const QRectF &iconRect) const;

private:
    void updateFolderPixmap();

    SwipeLauncherFolderButton *controller; // 0x68
    const QPixmap *folderPixmap;           // 0x6c
    LauncherPage *folderPage;              // 0x70
};

#endif /* SWIPELAUNCHERFOLDERBUTTONVIEW_H_ */
