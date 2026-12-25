#ifndef SWIPEHOMEAPPLICATION_H_
#define SWIPEHOMEAPPLICATION_H_

#include <QSet>
#include <homeapplication.h>

class SwipeHomeApplication : public HomeApplication
{
    Q_OBJECT

public:
    SwipeHomeApplication(int &argc, char **argv, const QString &appIdentifier = QString());
    virtual ~SwipeHomeApplication();

signals:
    void panningStateChanged(bool isPanning);
    void stopPagedPanningRequested();

public slots:
    void applyPanningState(bool senderIsPanning);

private:
    void loadTranslations();

    QSet<QObject *> panningObjects; // 0x60
};

#endif /* SWIPEHOMEAPPLICATION_H_ */
