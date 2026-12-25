#include "simapplication.h"
#include "statusindicator.h"
#include <MImageWidget>
#include <QGraphicsLinearLayout>

SIMApplication::SIMApplication(QGraphicsItem *parent) :
    MStylableWidget(parent),
    icon(new MImageWidget),
    cellName(new CellNameStatusIndicator(context, this)),
    idleText(new IdleTextStatusIndicator(context, this))
{
    icon->setStyleName("SIMApplicationIcon");

    QGraphicsLinearLayout *iconLayout = new QGraphicsLinearLayout(Qt::Vertical);
    iconLayout->setContentsMargins(0, 0, 0, 0);
    iconLayout->setSpacing(0);
    iconLayout->addItem(icon);
    iconLayout->addStretch();

    QGraphicsLinearLayout *textLayout = new QGraphicsLinearLayout(Qt::Vertical);
    textLayout->setContentsMargins(0, 0, 0, 0);
    textLayout->setSpacing(0);
    connect(cellName, SIGNAL(valueChanged()), this, SLOT(updateVisibility()));
    connect(idleText, SIGNAL(valueChanged()), this, SLOT(updateVisibility()));
    textLayout->addItem(new SIMApplicationNameStatusIndicator(context, this));
    textLayout->addItem(cellName);
    textLayout->addItem(idleText);
    textLayout->addStretch();

    QGraphicsLinearLayout *layout = new QGraphicsLinearLayout(Qt::Horizontal);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);
    layout->addItem(iconLayout);
    layout->addItem(textLayout);
    setLayout(layout);

    updateVisibility();
}

void SIMApplication::updateVisibility()
{
    const bool visible = cellName->hasValue() || idleText->hasValue();
    setStyleName(visible ? "" : "Hidden");
    setVisible(visible);
}

SIMApplication::~SIMApplication()
{
}

void SIMApplication::applyStyle()
{
    icon->setImage(style()->iconId(), style()->iconSize());
    MStylableWidget::applyStyle();
}
