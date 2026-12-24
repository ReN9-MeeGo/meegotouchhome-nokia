#ifndef BACKUPSERVICE_H_
#define BACKUPSERVICE_H_

#include <QObject>

// sizeof 0x8
class BackupService : public QObject
{
    Q_OBJECT

public:
    BackupService(QObject *parent = NULL);
    virtual ~BackupService();
    uchar backupStarts();
    uchar restoreStarts();
    uchar backupFinished();
    uchar restoreFinished();

signals:
    void backupOperationStarted();
    void backupOperationFinished();
};

#endif /* BACKUPSERVICE_H_ */
