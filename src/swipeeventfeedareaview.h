#ifndef SWIPEEVENTFEEDAREAVIEW_H_
#define SWIPEEVENTFEEDAREAVIEW_H_

#include <MGConfItem>
#include <MWidgetView>
#include <QElapsedTimer>
#include <QList>
#include <QTimer>
#include <contextproperty.h>
#include "swipeeventfeedareamodel.h"
#include "swipeeventfeedareastyle.h"
#include "swipeeventfeeditem.h"

class MAbstractLayoutPolicy;
class MAbstractWidgetAnimation;
class MButton;
class MLabel;
class MLayout;
class MLinearLayoutPolicy;
class MStylableWidget;
class SwipeEventFeedArea;

// sizeof 0xa8
class SwipeEventFeedAreaView : public MWidgetView
{
    Q_OBJECT
    M_VIEW(SwipeEventFeedAreaModel, SwipeEventFeedAreaStyle)

public:
    SwipeEventFeedAreaView(SwipeEventFeedArea *controller);
    virtual ~SwipeEventFeedAreaView();

public slots:
    void retranslateView();

private slots:
    void addItems(SwipeEventFeedItemList items);
    void removeItems(SwipeEventFeedItemList items);
    void removeAnimatedItemFromLayout();
    void disableRefreshButton();
    void enableRefreshButton();
    void setEventFeedHeaderVisible(bool visible = false);
    void initiateSyncFWRefresh();
    void executeRefreshActions();
    void refreshAutoUpdateTimer();
    void updateNetworkAvailability();
    void restartElapsedSinceUpdateTimer();
    void updateItemVisibility();

protected:
    virtual void updateData(const QList<const char *> &modifications);
    virtual void setupModel();
    virtual void applyStyle();

private:
    int insertItemId(qlonglong id);
    void updateHeaderVisibility();

    SwipeEventFeedArea *controller;            // 0xc
    MAbstractLayoutPolicy *unused10;           // 0x10
    QList<qlonglong> itemIds;                  // 0x14
    MStylableWidget *headerContainer;          // 0x18
    MLabel *header;                            // 0x1c
    MButton *refreshButton;                    // 0x20
    QTimer refreshButtonTimer;                 // 0x24
    MAbstractWidgetAnimation *headerAnimation; // 0x3c
    bool headerVisible;                        // 0x40
    MGConfItem autoUpdateInterval;             // 0x44
    QTimer autoUpdateTimer;                    // 0x50
    QElapsedTimer elapsedSinceUpdate;          // 0x68
    ContextProperty networkState;              // 0x78
    MLayout *layout;                           // 0x84
    MLinearLayoutPolicy *layoutPolicy;         // 0x88
    QTimer visibilityTimer;                    // 0x8c
};

#endif /* SWIPEEVENTFEEDAREAVIEW_H_ */
