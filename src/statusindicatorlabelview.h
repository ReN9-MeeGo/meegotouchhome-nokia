#ifndef STATUSINDICATORLABELVIEW_H_
#define STATUSINDICATORLABELVIEW_H_

#include <MWidgetView>
#include "statusindicatorlabelstyle.h"
#include "statusindicatormodel.h"

class MLabel;
class StatusIndicator;

// sizeof 0x14
class StatusIndicatorLabelView : public MWidgetView
{
    Q_OBJECT
    M_VIEW(StatusIndicatorModel, StatusIndicatorLabelStyle)

public:
    StatusIndicatorLabelView(StatusIndicator *controller);
    virtual ~StatusIndicatorLabelView();

protected slots:
    virtual void updateData(const QList<const char *> &modifications);

protected:
    virtual void setupModel();
    virtual void applyStyle();

private:
    StatusIndicator *controller; // 0xc
    MLabel *label;               // 0x10
};

#endif /* STATUSINDICATORLABELVIEW_H_ */
