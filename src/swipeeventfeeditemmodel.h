#ifndef SWIPEEVENTFEEDITEMMODEL_H_
#define SWIPEEVENTFEEDITEMMODEL_H_

#include <MWidgetModel>
#include <QDateTime>
#include <QPair>
#include <QList>

class SwipeEventFeedItemModel : public MWidgetModel
{
    Q_OBJECT
    M_MODEL(SwipeEventFeedItemModel)

public:
    typedef QPair<QString, QString> ImageItem;
    typedef QList<ImageItem> ImageItemList;

private:
    M_MODEL_PROPERTY(QString, icon, Icon, true, QString())
    M_MODEL_PROPERTY(QString, title, Title, true, QString())
    M_MODEL_PROPERTY(QString, body, Body, true, QString())
    M_MODEL_PROPERTY(QString, footer, Footer, true, QString())
    M_MODEL_PROPERTY(SwipeEventFeedItemModel::ImageItemList, imageList, ImageList, true, SwipeEventFeedItemModel::ImageItemList())
    M_MODEL_PROPERTY(QDateTime, timestamp, Timestamp, true, QDateTime())
    M_MODEL_PROPERTY(QString, sourceName, SourceName, true, QString())
    M_MODEL_PROPERTY(QString, sourceDisplayName, SourceDisplayName, true, QString())
};

#endif /* SWIPEEVENTFEEDITEMMODEL_H_ */
