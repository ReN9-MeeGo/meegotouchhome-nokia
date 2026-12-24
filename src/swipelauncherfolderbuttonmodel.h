#ifndef SWIPELAUNCHERFOLDERBUTTONMODEL_H_
#define SWIPELAUNCHERFOLDERBUTTONMODEL_H_

#include "swipelauncherbuttonmodel.h"
#include <launcherpage.h>
#include <QSharedPointer>

// no Q_OBJECT: the original has no metaobject for this class
class SwipeLauncherFolderButtonModel : public SwipeLauncherButtonModel
{
    M_MODEL(SwipeLauncherFolderButtonModel)

    M_MODEL_PROPERTY(QSharedPointer<LauncherPage>, folderPage, FolderPage, true, QSharedPointer<LauncherPage>())
};

#endif /* SWIPELAUNCHERFOLDERBUTTONMODEL_H_ */
