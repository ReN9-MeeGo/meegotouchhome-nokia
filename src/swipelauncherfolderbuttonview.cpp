#include "swipelauncherfolderbuttonview.h"
#include "swipelauncherfolderbutton.h"
#include "swipelauncherpage.h"
#include <MTheme>
#include <MViewCreator>
#include <QIcon>
#include <QPainter>

SwipeLauncherFolderButtonView::SwipeLauncherFolderButtonView(SwipeLauncherFolderButton *controller) :
    SwipeLauncherButtonView(controller),
    controller(controller),
    folderPixmap(NULL),
    folderPage(NULL)
{
}

SwipeLauncherFolderButtonView::~SwipeLauncherFolderButtonView()
{
    if (folderPixmap != NULL) {
        MTheme::releasePixmap(folderPixmap);
    }
}

void SwipeLauncherFolderButtonView::drawIcon(QPainter *painter, const QRectF &iconRect) const
{
    if (folderPixmap != NULL) {
        painter->drawPixmap(iconRect.x(), iconRect.y(), *folderPixmap);
    }

    if (!model()->folderPage().isNull()) {
        qreal x = iconRect.center().x() - style()->smallIconSize().width() - style()->smallIconSpacing() / 2;
        qreal y = iconRect.center().y() - style()->smallIconSize().height() - style()->smallIconSpacing() / 2;

        for (int i = 0; i < model()->folderPage()->model()->launcherButtons().count() && i < 4; i++) {
            QRect rect(x + (style()->smallIconSize().width() + style()->smallIconSpacing()) * (i % 2),
                       y + (style()->smallIconSize().height() + style()->smallIconSpacing()) * (i / 2),
                       style()->smallIconSize().width(), style()->smallIconSize().height());
            QSharedPointer<SwipeLauncherButton> button = model()->folderPage()->model()->launcherButtons().at(i).dynamicCast<SwipeLauncherButton>();
            if (!button.isNull()) {
                button->buttonView();
                if (!button->model()->icon().isNull()) {
                    button->model()->icon().paint(painter, rect);
                } else if (!button->model()->iconID().isNull()) {
                    const QPixmap *pixmap = MTheme::pixmap(button->model()->iconID(), rect.size());
                    if (pixmap != NULL) {
                        painter->drawPixmap(rect, *pixmap);
                        MTheme::releasePixmap(pixmap);
                    }
                }
            }
        }
    }
}

void SwipeLauncherFolderButtonView::updateData(const QList<const char *> &modifications)
{
    bool updateNeeded = false;
    const char *member;
    foreach (member, modifications) {
        if (member == SwipeLauncherFolderButtonModel::FolderPage) {
            if (folderPage != NULL) {
                disconnect(folderPage, SIGNAL(buttonListChanged()), this, SLOT(cacheContents()));
                disconnect(folderPage, SIGNAL(buttonMoved(LauncherPage*)), this, SLOT(cacheContents()));
            }
            folderPage = model()->folderPage().dynamicCast<SwipeLauncherPage>().data();
            if (folderPage != NULL) {
                connect(folderPage, SIGNAL(buttonListChanged()), this, SLOT(cacheContents()));
                connect(folderPage, SIGNAL(buttonMoved(LauncherPage*)), this, SLOT(cacheContents()));
            }
            updateNeeded = true;
        } else if (member == SwipeLauncherButtonModel::Removable) {
            updateFolderPixmap();
            updateNeeded = true;
        }
    }
    if (updateNeeded && isCached()) {
        cacheContents();
    }
    SwipeLauncherButtonView::updateData(modifications);
}

void SwipeLauncherFolderButtonView::setupModel()
{
    QList<const char *> modifications;
    updateData(modifications << SwipeLauncherFolderButtonModel::FolderPage);
    SwipeLauncherButtonView::setupModel();
}

void SwipeLauncherFolderButtonView::applyStyle()
{
    updateFolderPixmap();
    SwipeLauncherButtonView::applyStyle();
}

void SwipeLauncherFolderButtonView::updateFolderPixmap()
{
    if (folderPixmap != NULL) {
        MTheme::releasePixmap(folderPixmap);
    }
    folderPixmap = MTheme::pixmap(model()->removable() ? style()->emptyIconId() : style()->iconId(), style()->iconSize());
}

M_REGISTER_VIEW_NEW(SwipeLauncherFolderButtonView, SwipeLauncherFolderButton)
