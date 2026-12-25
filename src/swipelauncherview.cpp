#include "swipelauncherview.h"
#include "swipelauncher.h"
#include "swipelauncherpage.h"
#include "itemtransformanchor.h"
#include "mainwindow.h"
#include <MAction>
#include <MLayout>
#include <MLinearLayoutPolicy>
#include <MLocale>
#include <MNavigationBar>
#include <MSceneManager>
#include <MToolBar>
#include <MViewCreator>
#include <QTapAndHoldGesture>

SwipeLauncherView::SwipeLauncherView(SwipeLauncher *controller) :
    MWidgetView(controller),
    layout(new MLayout),
    layoutPolicy(new MLinearLayoutPolicy(layout, Qt::Vertical)),
    controller(controller),
    doneAction(NULL),
    newFolderAction(NULL),
    editModeNavigationBar(NULL),
    navigationBarAnchor(NULL)
{
    layout->setContentsMargins(0, 0, 0, 0);
    controller->setLayout(layout);

    connect(controller, SIGNAL(retranslateRequested()), this, SLOT(retranslateEditModeActions()));
    connect(controller, SIGNAL(editModeEnteredOutsideButton()), this, SLOT(playEditModeEnterFeedback()));
}

SwipeLauncherView::~SwipeLauncherView()
{
    // The model holds the pages in shared pointers, so the layout must not delete them
    foreach (QSharedPointer<LauncherPage> page, model()->launcherPages()) {
        if (!page.isNull()) {
            removePageFromLayout(page.data());
        }
    }

    if (editModeNavigationBar != NULL) {
        editModeNavigationBar->model()->toolBar()->setVisible(false);
    }
}

void SwipeLauncherView::updateData(const QList<const char *> &modifications)
{
    MWidgetView::updateData(modifications);

    const char *member;
    foreach (member, modifications) {
        if (member == LauncherModel::LauncherPages) {
            updateLayoutFromModel();
            if (model()->launcherPages().isEmpty()) {
                controller->disableEditMode();
            }
        } else if (member == SwipeLauncherModel::EditModeEnabled) {
            setEditModeEnabled(model()->editModeEnabled());
        }
    }
}

void SwipeLauncherView::updateLayoutFromModel()
{
    if (!model()->launcherPages().isEmpty()) {
        QSharedPointer<LauncherPage> mainPage = model()->launcherPages().first();
        if (!mainPage.isNull()) {
            if (layout->count() == 0 || layout->itemAt(0) != mainPage.data()) {
                if (layout->count() > 0) {
                    layout->removeAt(0);
                    mainPage->setParentItem(controller);
                }
                layoutPolicy->insertItem(0, mainPage.data());
            }
        }

        // The other pages are folders
        for (int i = 1; i < model()->launcherPages().count(); i++) {
            QSharedPointer<LauncherPage> page = model()->launcherPages().at(i);
            if (!page.isNull() && page->parentItem() == NULL) {
                page->setStyleName("folderPage");
                static_cast<SwipeLauncherPage *>(page.data())->setViewportClippingEnabled(true);
                page->setVisible(false);
            }
        }
    }
}

void SwipeLauncherView::applyStyle()
{
    MWidgetView::applyStyle();

    connect(controller, SIGNAL(retranslateRequested()), this, SLOT(setButtonStyleDependingOnLanguage()), Qt::UniqueConnection);
    setButtonStyleDependingOnLanguage();
}

void SwipeLauncherView::setButtonStyleDependingOnLanguage()
{
    QString customLanguages = style()->customButtonStyleLanguages();
    if (!customLanguages.isEmpty()) {
        MLocale locale;
        QString language = locale.language();
        bool styleNameSet = false;
        foreach (const QString &customLanguage, customLanguages.split(" ")) {
            if (language == customLanguage) {
                controller->setButtonStyleName("Language_" + customLanguage);
                styleNameSet = true;
            }
        }
        if (!styleNameSet) {
            controller->setButtonStyleName(QString());
        }
    }
}

void SwipeLauncherView::setEditModeEnabled(bool enabled)
{
    if (enabled) {
        if (editModeNavigationBar == NULL) {
            createEditModeNavigationBar();
        }
        navigationBarAnchor->anchor();
        MainWindow::instance()->sceneManager()->appearSceneWindow(editModeNavigationBar);
    } else {
        if (editModeNavigationBar != NULL) {
            navigationBarAnchor->release();
            MainWindow::instance()->sceneManager()->disappearSceneWindow(editModeNavigationBar);
        }
    }
    updatePageMaximumHeight();
    QTapAndHoldGesture::setTimeout(enabled ? style()->editModeDragStartHoldTimeout() : -1);
}

void SwipeLauncherView::createEditModeNavigationBar()
{
    editModeNavigationBar = new MNavigationBar;
    editModeNavigationBar->setArrowIconVisible(false);
    editModeNavigationBar->setEscapeButtonVisible(false);
    editModeNavigationBar->dockToolBar(createEditModeToolBar(editModeNavigationBar));
    editModeNavigationBar->setObjectName("SwipeLauncherEditModeButtonBarWindow");
    editModeNavigationBar->setStyleName("MNavigationBarStyleInverted");
    navigationBarAnchor = new ItemTransformAnchor(editModeNavigationBar, controller->parentItem()->toGraphicsObject(), this);
}

MToolBar *SwipeLauncherView::createEditModeToolBar(QGraphicsWidget *parent)
{
    doneAction = new MAction(parent);
    doneAction->setLocation(MAction::ToolBarLocation);
    connect(doneAction, SIGNAL(triggered()), controller, SLOT(disableEditMode()));

    newFolderAction = new MAction(parent);
    newFolderAction->setLocation(MAction::ToolBarLocation);
    connect(newFolderAction, SIGNAL(triggered()), controller, SLOT(createNewFolder()));

    retranslateEditModeActions();

    MToolBar *toolBar = new MToolBar(parent, "");
    toolBar->setObjectName("SwipeLauncherEditModeToolbar");
    toolBar->setStyleName("MToolBarStyleInverted");
    toolBar->addAction(doneAction);
    toolBar->addAction(newFolderAction);
    return toolBar;
}

void SwipeLauncherView::retranslateEditModeActions()
{
    if (doneAction != NULL) {
        //% "Done"
        doneAction->setText(qtTrId("qtn_comm_command_done"));
    }
    if (newFolderAction != NULL) {
        //% "New folder"
        newFolderAction->setText(qtTrId("qtn_home_launcher_new_folder"));
    }
}

void SwipeLauncherView::setGeometry(const QRectF &rect)
{
    MWidgetView::setGeometry(rect);
    updatePageMaximumHeight();
}

void SwipeLauncherView::removePageFromLayout(LauncherPage *page)
{
    layout->removeItem(page);
    page->setParentItem(NULL);
}

void SwipeLauncherView::playEditModeEnterFeedback()
{
    style()->editModeEnterFeedback().play();
}

void SwipeLauncherView::updatePageMaximumHeight()
{
    if (model()->launcherPages().count() > 0) {
        model()->launcherPages().first()->setMaximumHeight(
            style()->maximumSize().height() - (model()->editModeEnabled() ? editModeNavigationBar->size().height() : 0));
    }
}

M_REGISTER_VIEW_NEW(SwipeLauncherView, SwipeLauncher)
