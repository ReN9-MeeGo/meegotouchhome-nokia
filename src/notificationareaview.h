#ifndef NOTIFICATIONAREAVIEW_H_
#define NOTIFICATIONAREAVIEW_H_

#include <MWidgetView>
#include <QTimeLine>
#include "notificationareamodel.h"
#include "notificationareastyle.h"

class MButton;
class MLabel;
class MLayout;
class MLinearLayoutPolicy;
class MStylableWidget;
class NotificationArea;

// sizeof 0x30
class NotificationAreaView : public MWidgetView
{
    Q_OBJECT
    M_VIEW(NotificationAreaModel, NotificationAreaStyle)

public:
    NotificationAreaView(NotificationArea *controller);
    virtual ~NotificationAreaView();

signals:
    void clearedAll();

public slots:
    void retranslateView();

private slots:
    void clearAllAnimationFrame(int frame);
    void updateBannerLayoutPolicy();
    void updateNotificationAreaVisibility();

protected:
    virtual void updateData(const QList<const char *> &modifications);
    virtual void applyStyle();

private:
    //! Starts the animation that removes the banners one by one
    void startClearAllAnimation();
    //! Shows the clear button only if there are user removable banners
    void updateClearButton();
    //! Removes the header after the last banner
    void removeHeaderIfEmpty();

    NotificationArea *controller;      // 0xc
    MLinearLayoutPolicy *bannerPolicy; // 0x10
    MButton *clearButton;              // 0x14
    MLabel *header;                    // 0x18
    MStylableWidget *headerContainer;  // 0x1c
    QTimeLine clearAllTimeLine;        // 0x20
    int clearedBanners;                // 0x28
    MLayout *layout;                   // 0x2c
};

#endif /* NOTIFICATIONAREAVIEW_H_ */
