#ifndef SWIPEEVENTFEEDAREAMODEL_H_
#define SWIPEEVENTFEEDAREAMODEL_H_

#include <MWidgetModel>
#include <QSet>
#include <QString>

class SwipeEventFeedAreaModel : public MWidgetModel
{
    Q_OBJECT
    M_MODEL(SwipeEventFeedAreaModel)

    M_MODEL_PROPERTY(int, maximumFeedItemCount, MaximumFeedItemCount, true, 0)
    M_MODEL_PROPERTY(QSet<QString>, refreshActions, RefreshActions, true, QSet<QString>())
};

#endif /* SWIPEEVENTFEEDAREAMODEL_H_ */
