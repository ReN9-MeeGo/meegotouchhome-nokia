#include "itemtransformanchor.h"
#include <QGraphicsObject>
#include <QTransform>

ItemTransformAnchor::ItemTransformAnchor(QGraphicsItem *item, QGraphicsObject *anchorItem, QObject *parent) :
    QObject(parent),
    item(item),
    anchorItem(anchorItem)
{
}

void ItemTransformAnchor::anchor()
{
    connect(anchorItem, SIGNAL(xChanged()), this, SLOT(translateWidget()));
    connect(anchorItem, SIGNAL(yChanged()), this, SLOT(translateWidget()));
    item->resetTransform();
    position = anchorItem->pos();
}

void ItemTransformAnchor::release()
{
    disconnect(anchorItem, SIGNAL(xChanged()), this, NULL);
    disconnect(anchorItem, SIGNAL(yChanged()), this, NULL);
}

void ItemTransformAnchor::translateWidget()
{
    QPointF translation = anchorItem->pos() - position;
    item->setTransform(QTransform::fromTranslate(translation.x(), translation.y()), false);
}
