#ifndef SWIPELAUNCHERBUTTONVIEW_H_
#define SWIPELAUNCHERBUTTONVIEW_H_

#include <QPixmap>
#include <QPointF>
#include <launcherbuttonview.h>
#include "swipelauncherbuttonmodel.h"
#include "swipelauncherbuttonstyle.h"

class QGraphicsScale;
class QParallelAnimationGroup;
class QPropertyAnimation;
class SwipeCloseButton;
class SwipeLauncherButton;

// sizeof 0x68
class SwipeLauncherButtonView : public LauncherButtonView
{
    Q_OBJECT
    M_VIEW(SwipeLauncherButtonModel, SwipeLauncherButtonStyle)
    Q_PROPERTY(qreal zoom READ zoom WRITE setZoom)

public:
    SwipeLauncherButtonView(SwipeLauncherButton *controller);
    virtual ~SwipeLauncherButtonView();
    qreal zoom() const;
    void setZoom(qreal zoom);
    virtual void paint(QPainter *painter, const QStyleOptionGraphicsItem *option, QWidget *widget);
    virtual void setGeometry(const QRectF &rect);
    virtual QRectF boundingRect() const;

signals:
    void closed();

protected slots:
    void cacheContents();
    void clearCache();
    void enableCache();
    void disableCache();

private slots:
    void informStateAnimated();

protected:
    virtual void cancelEvent(MCancelEvent *event);
    virtual void updateData(const QList<const char *> &modifications);
    virtual void setupModel();
    virtual void applyStyle();
    bool isCached() const;

private:
    void editModeChanged(SwipeLauncherButtonModel::EditModeState oldMode, SwipeLauncherButtonModel::EditModeState newMode);
    void updateStyleMode();
    void updateCloseButton();
    void startStyleAnimation();
    void setDropShadowVisible(bool visible);
    void updateCloseButtonVisibility();
    void startCloseAnimation();
    void cancelCloseAnimation();
    void drawDropShadow(QPainter *painter);

    SwipeLauncherButton *controller;         // 0x28
    QGraphicsScale *scale;                   // 0x2c
    QPropertyAnimation *opacityAnimation;    // 0x30
    QPropertyAnimation *zoomAnimation;       // 0x34
    QParallelAnimationGroup *animationGroup; // 0x38
    SwipeCloseButton *closeButton;           // 0x3c
    qreal dropShadowRadius;                  // 0x40
    bool dropShadowVisible;                  // 0x44
    SwipeLauncherButtonModel::EditModeState editMode; // 0x48
    QPixmap cache;                           // 0x4c
    QPointF cacheOffset;                     // 0x58
    bool cacheEnabled;                       // 0x60
    bool animationsEnabled;                  // 0x61
    QString styleMode;                       // 0x64
};

#endif /* SWIPELAUNCHERBUTTONVIEW_H_ */
