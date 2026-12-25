#ifndef STATUSINDICATOR_H_
#define STATUSINDICATOR_H_

#include <MWidgetController>
#include <QList>
#include <QVariant>
#include "statusindicatormodel.h"

class ApplicationContext;
class ContextItem;

// sizeof 0x20
class StatusIndicator : public MWidgetController
{
    Q_OBJECT
    M_CONTROLLER(StatusIndicator)
    Q_PROPERTY(QVariant value READ value WRITE setValue)

public:
    explicit StatusIndicator(QGraphicsItem *parent = NULL);
    virtual ~StatusIndicator();
    virtual void updateGeometry();

protected:
    void setValue(QVariant value);
    QVariant value() const;
    void setStyleNameAndUpdate(const QString &name);
    ContextItem *createContextItem(ApplicationContext &context, const QString &key);

private:
    QList<ContextItem *> contextItems; // 0x1c
};

// sizeof 0x24
class SIMApplicationNameStatusIndicator : public StatusIndicator
{
    Q_OBJECT

public:
    explicit SIMApplicationNameStatusIndicator(ApplicationContext &context, QGraphicsItem *parent = NULL);
    virtual ~SIMApplicationNameStatusIndicator();

private slots:
    void menuTitleChanged();

private:
    ContextItem *menuTitle; // 0x20
};

// sizeof 0x28
class CellNameStatusIndicator : public StatusIndicator
{
    Q_OBJECT

public:
    explicit CellNameStatusIndicator(ApplicationContext &context, QGraphicsItem *parent = NULL);
    virtual ~CellNameStatusIndicator();
    bool hasValue() const;

signals:
    void valueChanged();

private slots:
    void cellNameChanged();

private:
    ContextItem *cellName;        // 0x20
    ContextItem *cellNameEnabled; // 0x24
};

// sizeof 0x24
class IdleTextStatusIndicator : public StatusIndicator
{
    Q_OBJECT

public:
    explicit IdleTextStatusIndicator(ApplicationContext &context, QGraphicsItem *parent = NULL);
    virtual ~IdleTextStatusIndicator();
    bool hasValue() const;

signals:
    void valueChanged();

private slots:
    void idleTextChanged();

private:
    ContextItem *idleText; // 0x20
};

#endif /* STATUSINDICATOR_H_ */
