#ifndef SWIPEEVENTFEEDAREA_H_
#define SWIPEEVENTFEEDAREA_H_

#include <MWidgetController>
#include <QDateTime>
#include <QHash>
#include <QMap>
#include <QPair>
#include <QSqlDatabase>
#include <QTimer>
#include <QUrl>
#include <QVariant>
#include "swipeeventfeedareamodel.h"
#include "swipeeventfeeditem.h"

class QSqlTableModel;

namespace MeeGo { class QmDisplayState; }
namespace Thumbnails { class Thumbnailer; }

struct SwipeEventFeedItemData
{
    SwipeEventFeedItemData(qlonglong id) : id(id), item(NULL), video(false) {}

    qlonglong id;                                  // 0x0
    SwipeEventFeedItem *item;                      // 0x8
    QString title;                                 // 0xc
    QString body;                                  // 0x10
    QString footer;                                // 0x14
    QString action;                                // 0x18
    QString url;                                   // 0x1c
    QString sourceName;                            // 0x20
    QString sourceDisplayName;                     // 0x24
    QPair<QString, QString> icon;                  // 0x28
    QList<QPair<QString, QString> > images;        // 0x30
    bool video;                                    // 0x34
};

// sizeof 0xd8
class SwipeEventFeedArea : public MWidgetController
{
    Q_OBJECT
    M_CONTROLLER(SwipeEventFeedArea)

public:
    SwipeEventFeedArea(QGraphicsItem *parent = NULL);
    virtual ~SwipeEventFeedArea();
    int itemCount() const;
    qlonglong addItem(const QMap<QString, QVariant> &parameters);
    void updateItem(qlonglong id, const QMap<QString, QVariant> &parameters);
    void removeItem(qlonglong id);
    void removeItemsBySourceName(const QString &sourceName);
    void addRefreshAction(const QString &action);

signals:
    void itemsAdded(SwipeEventFeedItemList items);
    void itemsRemoved(SwipeEventFeedItemList items);
    void retranslateUiRequested();
    void refreshFeedItemsRequested();
    void benchmarkEvent(const QString &event);

public slots:
    bool restoreItems();

private slots:
    void setThumbnailPath(const QUrl &fileUri, const QUrl &thumbnailUri);
    void refreshVisibleItems();
    void registerPanningState(bool panning);
    void updateProcessingEnabledStatus();
    void clearAllRelatedItems(SwipeEventFeedItem *item);
    void updateThumbnails();
    void commit();

protected:
    virtual void retranslateUi();

private:
    bool openDatabase();
    void removeDatabaseFiles();
    bool initializeEvents();
    bool initializeImages();
    bool initializeRefreshActions();
    bool createEventsTable();
    bool createImagesTable();
    bool createRefreshActionsTable();
    void selectAll();
    void loadItems();
    void execSQL(const QString &statement, const QVariantList &values = QVariantList());
    void normalizeParameters(QMap<QString, QVariant> &parameters);
    SwipeEventFeedItemData *findItem(qlonglong id);
    void removeItem(QMap<QDateTime, SwipeEventFeedItemData>::iterator it);
    SwipeEventFeedItem *createItem(QDateTime timestamp, SwipeEventFeedItemData &data);
    void updateItemImages(SwipeEventFeedItemData &data);
    void requestThumbnails(const SwipeEventFeedItemData &data);
    void requestThumbnails(const QStringList &paths, const QString &flavor);
    bool needsThumbnails(const SwipeEventFeedItemData &data);
    void connectItem(SwipeEventFeedItem *item);
    void disconnectItem(SwipeEventFeedItem *item);
    bool hasFreeSpace(const QString &path, unsigned int kilobytes);
    static bool isValid(const QMap<QString, QVariant> &parameters);
    static QString mimeType(const QString &path);
    static void fetchAll(QSqlTableModel *model);

    QSqlDatabase database;                         // 0x1c
    QSqlTableModel *events;                        // 0x20
    int eventIdField;                              // 0x24
    int titleField;                                // 0x28
    int bodyField;                                 // 0x2c
    int timestampField;                            // 0x30
    int footerField;                               // 0x34
    int actionField;                               // 0x38
    int urlField;                                  // 0x3c
    int sourceDisplayNameField;                    // 0x40
    int sourceNameField;                           // 0x44
    QSqlTableModel *images;                        // 0x48
    int imageIdField;                              // 0x4c
    int positionField;                             // 0x50
    int originalPathField;                         // 0x54
    int thumbnailPathField;                        // 0x58
    int typeField;                                 // 0x5c
    QSqlTableModel *refreshActions;                // 0x60
    int refreshActionField;                        // 0x64
    Thumbnails::Thumbnailer *thumbnailer;          // 0x68
    qlonglong lastId;                              // 0x70
    bool processingEnabled;                        // 0x78
    bool panning;                                  // 0x79
    MeeGo::QmDisplayState *displayState;           // 0x7c
    QHash<QString, QString> thumbnailPaths;        // 0x80
    bool committed;                                // 0x84
    QMap<QDateTime, SwipeEventFeedItemData> items; // 0x88
    QTimer thumbnailTimer;                         // 0x8c
    QTimer commitTimer;                            // 0xa4
    QTimer refreshTimer;                           // 0xbc
};

#endif /* SWIPEEVENTFEEDAREA_H_ */
