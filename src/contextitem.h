#ifndef CONTEXTITEM_H_
#define CONTEXTITEM_H_

#include <QObject>
#include <QVariant>

// sizeof 0x8
class ContextItem : public QObject
{
    Q_OBJECT

public:
    virtual QVariant value() const = 0;
    virtual void subscribe() = 0;
    virtual void unsubscribe() = 0;

signals:
    void contentsChanged();
};

#endif /* CONTEXTITEM_H_ */
