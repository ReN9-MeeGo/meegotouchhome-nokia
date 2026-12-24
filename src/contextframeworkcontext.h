#ifndef CONTEXTFRAMEWORKCONTEXT_H_
#define CONTEXTFRAMEWORKCONTEXT_H_

#include <QString>

class ContextItem;

class ApplicationContext
{

public:
    virtual ContextItem *createContextItem(const QString &key) = 0;
};

class ContextFrameworkContext : public ApplicationContext
{

public:
    virtual ContextItem *createContextItem(const QString &key);
};

#endif /* CONTEXTFRAMEWORKCONTEXT_H_ */
