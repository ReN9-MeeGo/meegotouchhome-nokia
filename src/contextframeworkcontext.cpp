#include "contextframeworkcontext.h"
#include "contextframeworkitem.h"

ContextItem *ContextFrameworkContext::createContextItem(const QString &key)
{
    return new ContextFrameworkItem(key);
}

ContextFrameworkItem::ContextFrameworkItem(const QString &key) :
    property(key)
{
    connect(&property, SIGNAL(valueChanged()), this, SIGNAL(contentsChanged()));
}

QVariant ContextFrameworkItem::value() const
{
    return property.value();
}

void ContextFrameworkItem::subscribe()
{
    property.subscribe();
}

void ContextFrameworkItem::unsubscribe()
{
    property.unsubscribe();
}
