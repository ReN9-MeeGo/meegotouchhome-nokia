#include "backupserviceadaptor.h"
#include "backupservice.h"

BackupServiceAdaptor::BackupServiceAdaptor(QObject *parent) :
    QDBusAbstractAdaptor(parent)
{
    setAutoRelaySignals(true);
}

BackupServiceAdaptor::~BackupServiceAdaptor()
{
}

uchar BackupServiceAdaptor::backupFinished()
{
    return static_cast<BackupService *>(parent())->backupFinished();
}

uchar BackupServiceAdaptor::backupStarts()
{
    return static_cast<BackupService *>(parent())->backupStarts();
}

uchar BackupServiceAdaptor::restoreFinished()
{
    return static_cast<BackupService *>(parent())->restoreFinished();
}

uchar BackupServiceAdaptor::restoreStarts()
{
    return static_cast<BackupService *>(parent())->restoreStarts();
}
