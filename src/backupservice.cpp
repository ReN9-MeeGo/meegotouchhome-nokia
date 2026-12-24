#include "backupservice.h"

BackupService::BackupService(QObject *parent) :
    QObject(parent)
{
}

BackupService::~BackupService()
{
}

uchar BackupService::backupStarts()
{
    emit backupOperationStarted();
    return 0;
}

uchar BackupService::restoreStarts()
{
    emit backupOperationStarted();
    return 0;
}

uchar BackupService::backupFinished()
{
    emit backupOperationFinished();
    return 0;
}

uchar BackupService::restoreFinished()
{
    emit backupOperationFinished();
    return 0;
}
