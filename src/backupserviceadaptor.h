#ifndef BACKUPSERVICEADAPTOR_H_
#define BACKUPSERVICEADAPTOR_H_

#include <QDBusAbstractAdaptor>

// sizeof 0x8
class BackupServiceAdaptor : public QDBusAbstractAdaptor
{
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "com.nokia.backupclient")
    Q_CLASSINFO("D-Bus Introspection", ""
"  <interface name=\"com.nokia.backupclient\">\n"
"    <method name=\"backupStarts\">\n"
"      <arg direction=\"out\" type=\"y\"/>\n"
"    </method>\n"
"    <method name=\"backupFinished\">\n"
"      <arg direction=\"out\" type=\"y\"/>\n"
"    </method>\n"
"    <method name=\"restoreStarts\">\n"
"      <arg direction=\"out\" type=\"y\"/>\n"
"    </method>\n"
"    <method name=\"restoreFinished\">\n"
"      <arg direction=\"out\" type=\"y\"/>\n"
"    </method>\n"
"  </interface>\n"
        "")

public:
    BackupServiceAdaptor(QObject *parent);
    virtual ~BackupServiceAdaptor();

public slots:
    uchar backupFinished();
    uchar backupStarts();
    uchar restoreFinished();
    uchar restoreStarts();
};

#endif /* BACKUPSERVICEADAPTOR_H_ */
