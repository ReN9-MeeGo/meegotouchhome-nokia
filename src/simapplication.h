#ifndef SIMAPPLICATION_H_
#define SIMAPPLICATION_H_

#include <MStylableWidget>
#include "contextframeworkcontext.h"
#include "simapplicationstyle.h"

class CellNameStatusIndicator;
class IdleTextStatusIndicator;
class MImageWidget;

// sizeof 0x30
class SIMApplication : public MStylableWidget
{
    Q_OBJECT

public:
    SIMApplication(QGraphicsItem *parent = NULL);
    virtual ~SIMApplication();

private slots:
    void updateVisibility();

protected:
    virtual void applyStyle();

private:
    ContextFrameworkContext context;   // 0x1c
    MImageWidget *icon;                // 0x20
    CellNameStatusIndicator *cellName; // 0x24
    IdleTextStatusIndicator *idleText; // 0x28

    // the macro adds a member, which comes last in the target
    M_STYLABLE_WIDGET(SIMApplicationStyle)
};

#endif /* SIMAPPLICATION_H_ */
