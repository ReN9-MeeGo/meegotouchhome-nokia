#ifndef SWIPEEVENTFEEDDBUSADAPTOR_H_
#define SWIPEEVENTFEEDDBUSADAPTOR_H_

#include <QDBusAbstractAdaptor>
#include <QMap>
#include <QStringList>
#include <QVariant>

// sizeof 0x8
class SwipeEventFeedDBusAdaptor : public QDBusAbstractAdaptor
{
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "com.nokia.home.EventFeed")
    Q_CLASSINFO("D-Bus Introspection", ""
"  <interface name=\"com.nokia.home.EventFeed\">\n"
"    <method name=\"addItem\">\n"
"      <arg direction=\"in\" type=\"a{sv}\" name=\"parameters\"/>\n"
"      <arg direction=\"out\" type=\"x\"/>\n"
"      <annotation value=\"QMap &lt; QString, QVariant > \" name=\"com.trolltech.QtDBus.QtTypeName.In0\"/>\n"
"      <annotation value=\"qint64\" name=\"com.trolltech.QtDBus.QtTypeName.Out0\"/>\n"
"    </method>\n"
"    <method name=\"updateItem\">\n"
"      <arg direction=\"in\" type=\"x\" name=\"id\"/>\n"
"      <arg direction=\"in\" type=\"a{sv}\" name=\"parameters\"/>\n"
"      <annotation value=\"qint64\" name=\"com.trolltech.QtDBus.QtTypeName.In0\"/>\n"
"      <annotation value=\"QMap &lt; QString, QVariant > \" name=\"com.trolltech.QtDBus.QtTypeName.In1\"/>\n"
"    </method>\n"
"    <method name=\"removeItem\">\n"
"      <arg direction=\"in\" type=\"x\" name=\"id\"/>\n"
"      <annotation value=\"qint64\" name=\"com.trolltech.QtDBus.QtTypeName.In0\"/>\n"
"    </method>\n"
"    <method name=\"removeItemsBySourceName\">\n"
"      <arg direction=\"in\" type=\"s\" name=\"sourceName\"/>\n"
"    </method>\n"
"    <method name=\"addRefreshAction\">\n"
"      <arg direction=\"in\" type=\"s\" name=\"action\"/>\n"
"    </method>\n"
"    <signal name=\"refreshRequested\"/>\n"
"  </interface>\n"
        "")

public:
    SwipeEventFeedDBusAdaptor(QObject *parent);
    virtual ~SwipeEventFeedDBusAdaptor();

signals:
    void refreshRequested();

public slots:
    qlonglong addItem(const QMap<QString, QVariant> &parameters);
    void addRefreshAction(const QString &action);
    void removeItem(qlonglong id);
    void removeItemsBySourceName(const QString &sourceName);
    void updateItem(qlonglong id, const QMap<QString, QVariant> &parameters);
};

#endif /* SWIPEEVENTFEEDDBUSADAPTOR_H_ */
