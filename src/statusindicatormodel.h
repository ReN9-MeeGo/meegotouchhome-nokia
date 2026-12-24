#ifndef STATUSINDICATORMODEL_H_
#define STATUSINDICATORMODEL_H_

#include <MWidgetModel>
#include <QVariant>

class StatusIndicatorModel : public MWidgetModel
{
    Q_OBJECT
    M_MODEL(StatusIndicatorModel)

    M_MODEL_PROPERTY(QVariant, value, Value, true, QVariant())
    M_MODEL_PROPERTY(bool, animate, Animate, true, false)
};

#endif /* STATUSINDICATORMODEL_H_ */
