#ifndef CONTEXTFRAMEWORKITEM_H_
#define CONTEXTFRAMEWORKITEM_H_

#include <contextproperty.h>
#include "contextitem.h"

// sizeof 0x14
class ContextFrameworkItem : public ContextItem
{
    Q_OBJECT

public:
    ContextFrameworkItem(const QString &key);
    virtual QVariant value() const;
    virtual void subscribe();
    virtual void unsubscribe();

private:
    ContextProperty property; // 0x8
};

#endif /* CONTEXTFRAMEWORKITEM_H_ */
