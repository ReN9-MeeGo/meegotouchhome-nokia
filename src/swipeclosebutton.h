#ifndef SWIPECLOSEBUTTON_H_
#define SWIPECLOSEBUTTON_H_

#include <MButton>

// sizeof 0x1c
class SwipeCloseButton : public MButton
{
    Q_OBJECT

public:
    SwipeCloseButton(QGraphicsItem *parent = NULL);
    virtual ~SwipeCloseButton();

public slots:
    void deactivate();
};

#endif /* SWIPECLOSEBUTTON_H_ */
