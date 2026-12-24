#ifndef ITEMTRANSFORMANCHOR_H_
#define ITEMTRANSFORMANCHOR_H_

#include <QObject>
#include <QPointF>

class QGraphicsItem;
class QGraphicsObject;

// sizeof 0x18
class ItemTransformAnchor : public QObject
{
    Q_OBJECT

public:
    ItemTransformAnchor(QGraphicsItem *item, QGraphicsObject *anchorItem, QObject *parent = NULL);

public slots:
    void anchor();
    void release();

private slots:
    void translateWidget();

private:
    QPointF position;            // 0x8
    QGraphicsItem *item;         // 0x10
    QGraphicsObject *anchorItem; // 0x14
};

#endif /* ITEMTRANSFORMANCHOR_H_ */
