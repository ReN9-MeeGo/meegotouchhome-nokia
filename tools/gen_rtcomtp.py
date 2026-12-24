#!/usr/bin/env python3
"""Write src/rtcomtp.h and src/rtcomtp.cpp the way qt4-client-gen.py of telepathy-qt4 0.6
writes _gen/cli-channel.h and cli-channel-body.hpp, for Nokia's channel interfaces.
The input here is what the moc data and the strings of the target show."""
import os
R = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
N = 'com.nokia.Telepathy.Channel.Interface.'
# name, D-Bus interface, methods (reply, name, args), signals (name, args)
I = [
 ('DialStrings', 'com.Nokia.Telepathy.Channel.Interface.DialStrings',
  [('', 'SendDialString', 'uint streamID, const QString& dialString, uint duration, uint pause'),
   ('', 'CancelDialString', 'uint streamID'),
   ('RTComTp::StreamDialStringMap', 'GetCurrentDialStrings', '')],
  [('SendingDialString', 'uint streamID, const QString& dialString'), ('StoppedDialString', 'uint streamID, bool sent')]),
 ('Emergency', N + 'Emergency', [('QString', 'GetEmergencyService', '')], [('EmergencyServiceChanged', 'const QString& service')]),
 ('Mute', N + 'Mute', [('bool', 'GetMuteState', ''), ('', 'RequestMute', 'bool mute')], [('MuteStateChanged', 'bool muted')]),
 ('Persistent', N + 'Persistent', [], []),
 ('Privacy', 'org.freedesktop.Telepathy.Channel.Interface.Privacy.DRAFT', [], [('PrivacyServicesChanged', 'const QStringList& services')]),
 ('SMS', N + 'SMS', [], []),
 ('SkypeCallRate', N + 'Skype.CallRate', [('Tp::CurrencyAmount', 'GetCallRate', 'uint handle')], [('CallRateReceived', 'uint handle, const Tp::CurrencyAmount& callRate')]),
 ('SkypeGroupChat', N + 'Skype.GroupChat', [('', 'Leave', '')], [('TopicChanged', 'uint handle, const QString& newtopic')]),
 ('TpConference', 'org.freedesktop.Telepathy.Channel.Interface.Conference.DRAFT', [], [('ChannelMerged', 'const QDBusObjectPath& channel'), ('ChannelRemoved', 'const QDBusObjectPath& channel')]),
 ('VoicemailSkype', N + 'Voicemail.Skype', [], []),
]
LINE = {'DialStrings': 36, 'Emergency': 70, 'Mute': 103, 'Privacy': 168, 'SkypeCallRate': 233, 'SkypeGroupChat': 266, 'TpConference': 299}
h = '''// Written by tools/gen_rtcomtp.py; do not edit.
#ifndef RTCOMTP_H
#define RTCOMTP_H

#include <TelepathyQt4/Types>
#include <TelepathyQt4/AbstractInterface>
#include <TelepathyQt4/DBusProxy>
#include <TelepathyQt4/Channel>
#include <TelepathyQt4/Global>
#include <QtGlobal>
#include <QString>
#include <QObject>
#include <QVariant>
#include <QDBusPendingReply>

namespace RTComTp
{
struct TELEPATHY_QT4_EXPORT StreamDialStringMap : public QMap<uint, QString>
{
    inline StreamDialStringMap() : QMap<uint, QString>() {}
    inline StreamDialStringMap(const QMap<uint, QString>& a) : QMap<uint, QString>(a) {}

    inline StreamDialStringMap& operator=(const QMap<uint, QString>& a)
    {
        *(static_cast<QMap<uint, QString>*>(this)) = a;
        return *this;
    }
};
}

Q_DECLARE_METATYPE(RTComTp::StreamDialStringMap)

namespace RTComTp
{
namespace Client
{
'''
b = '''// Written by tools/gen_rtcomtp.py; do not edit.
#include "rtcomtp.h"

namespace RTComTp
{
namespace Client
{
'''
for n, dbus, methods, sigs in I:
    c = 'ChannelInterface%sInterface' % n
    h += f'''
class TELEPATHY_QT4_EXPORT {c} : public Tp::AbstractInterface
{{
    Q_OBJECT

public:
    static inline QLatin1String staticInterfaceName()
    {{
        return QLatin1String("{dbus}");
    }}

    {c}(const QString& busName, const QString& objectPath, QObject* parent = 0);
    {c}(const QDBusConnection& connection, const QString& busName, const QString& objectPath, QObject* parent = 0);
    {c}(Tp::DBusProxy *proxy);
    explicit {c}(const Tp::Client::ChannelInterface& mainInterface);
    {c}(const Tp::Client::ChannelInterface& mainInterface, QObject* parent);
'''
    if methods:
        h += '\npublic Q_SLOTS:\n'
    for k, (r, m, a) in enumerate(methods):
        args = ''.join(' << QVariant::fromValue(%s)' % x.split()[-1] for x in a.split(', ') if x)
        h += f'''    inline QDBusPendingReply<{r}> {m}({a + ", " if a else ""}int timeout = -1)
    {{
        if (!invalidationReason().isEmpty()) {{
            return QDBusPendingReply<{r}>(QDBusMessage::createError(
                invalidationReason(),
                invalidationMessage()
            ));
        }}

        QDBusMessage callMessage = QDBusMessage::createMethodCall(this->service(), this->path(),
                this->staticInterfaceName(), QLatin1String("{m}"));
''' + (f'        callMessage{args};\n' if args else '') + '''        return this->connection().asyncCall(callMessage, timeout);
    }
''' + ('\n' if k < len(methods) - 1 else '')
    if sigs:
        h += '\nQ_SIGNALS:\n' + ''.join('    void %s(%s);\n' % s for s in sigs)
    h += '''
protected:
    virtual void invalidate(Tp::DBusProxy *, const QString &, const QString &);
};
'''
    b += f'''
{c}::{c}(const QString& busName, const QString& objectPath, QObject *parent)
    : Tp::AbstractInterface(busName, objectPath, staticInterfaceName(), QDBusConnection::sessionBus(), parent)
{{
}}

{c}::{c}(const QDBusConnection& connection, const QString& busName, const QString& objectPath, QObject *parent)
    : Tp::AbstractInterface(busName, objectPath, staticInterfaceName(), connection, parent)
{{
}}

{c}::{c}(Tp::DBusProxy *proxy)
    : Tp::AbstractInterface(proxy, staticInterfaceName())
{{
}}

{c}::{c}(const Tp::Client::ChannelInterface& mainInterface)
    : Tp::AbstractInterface(mainInterface.service(), mainInterface.path(), staticInterfaceName(), mainInterface.connection(), mainInterface.parent())
{{
}}

{c}::{c}(const Tp::Client::ChannelInterface& mainInterface, QObject *parent)
    : Tp::AbstractInterface(mainInterface.service(), mainInterface.path(), staticInterfaceName(), mainInterface.connection(), parent)
{{
}}

void {c}::invalidate(Tp::DBusProxy *proxy,
        const QString &error, const QString &message)
{{
'''
    if sigs:   # line numbers of the original, seen in the SIGNAL() strings
        b += '#line %d "_gen/cli-channel-body.hpp"\n' % LINE[n]
    for s, a in sigs:
        t = ', '.join(x.rsplit(' ', 1)[0] for x in a.split(', '))   # not normalized
        b += '    disconnect(this, SIGNAL(%s(%s)), NULL, NULL);\n' % (s, t)
    b += ('\n' if sigs else '') + '''    Tp::AbstractInterface::invalidate(proxy, error, message);
}
'''
h += '}\n}\n\n#endif\n'
b += '}\n}\n\n#include "../build/moc/moc_rtcomtp.cpp"\n'
open(R + '/src/rtcomtp.h', 'w').write(h)
open(R + '/src/rtcomtp.cpp', 'w').write(b)
