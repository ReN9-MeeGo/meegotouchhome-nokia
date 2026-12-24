// PROVISIONAL: the part of libthumbnailer0's Thumbnails::Thumbnailer the home app uses. No
// SDK header exists; signatures are the exported symbols, parameter names are guesses and
// default arguments are not known, so pass every argument.
#ifndef THUMBNAILER_H
#define THUMBNAILER_H

#include <QObject>
#include <QList>
#include <QPixmap>
#include <QStringList>
#include <QUrl>

namespace Thumbnails {

// sizeof 0xc
class Thumbnailer : public QObject
{
    Q_OBJECT

public:
    Thumbnailer(QUrl defaultUri, QPixmap defaultPixmap);
    virtual ~Thumbnailer();

    bool request(QList<QUrl> &uris, QStringList &mimeTypes, bool sendPixmap, QString flavor,
                 QString scheduler, bool sendRest, bool useDefaults);

signals:
    void thumbnail(const QUrl &uri, const QUrl &thumbnailUri, const QPixmap &pixmap, const QString &flavor);

private:
    void *priv;
};

}

#endif
