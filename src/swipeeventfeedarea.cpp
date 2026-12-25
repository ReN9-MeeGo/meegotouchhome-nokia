#include "swipeeventfeedarea.h"
#include <MWidgetCreator>
#include <QApplication>
#include <QDebug>
#include <QDir>
#include <QStringList>
#include <QtSql>
#include <QVariant>
#include <qmdisplaystate.h>
#include <sys/vfs.h>
#include <thumbnailer.h>
#include "mainwindow.h"

M_REGISTER_WIDGET(SwipeEventFeedArea)

static const QString DATA_DIRECTORY("/.config/meegotouchhome-nokia");

// The database is not opened when fewer kilobytes than this are free
static const unsigned int REQUIRED_FREE_SPACE = 5000;
static const int MAXIMUM_ITEM_COUNT = 250;
static const int MAXIMUM_TEXT_LENGTH = 128;
static const int MAXIMUM_BODY_LENGTH = 512;
static const int MAXIMUM_IMAGE_COUNT = 3;
static const int VISIBLE_ITEMS_PER_REFRESH = 20;

SwipeEventFeedArea::SwipeEventFeedArea(QGraphicsItem *parent) :
    MWidgetController(new SwipeEventFeedAreaModel, parent),
    events(NULL),
    eventIdField(-1),
    titleField(-1),
    bodyField(-1),
    timestampField(-1),
    footerField(-1),
    actionField(-1),
    urlField(-1),
    images(NULL),
    imageIdField(-1),
    positionField(-1),
    originalPathField(-1),
    thumbnailPathField(-1),
    typeField(-1),
    thumbnailer(new Thumbnails::Thumbnailer(QUrl(), QPixmap())),
    lastId(0),
    processingEnabled(true),
    panning(false),
    displayState(new MeeGo::QmDisplayState(this)),
    committed(true)
{
    connect(qApp, SIGNAL(panningStateChanged(bool)), this, SLOT(registerPanningState(bool)));
    connect(displayState, SIGNAL(displayStateChanged(MeeGo::QmDisplayState::DisplayState)), this, SLOT(updateProcessingEnabledStatus()));
    connect(MainWindow::instance(), SIGNAL(displayEntered()), this, SLOT(updateProcessingEnabledStatus()));
    connect(MainWindow::instance(), SIGNAL(displayExited()), this, SLOT(updateProcessingEnabledStatus()));
    connect(thumbnailer, SIGNAL(thumbnail(QUrl, QUrl, QPixmap, QString)), this, SLOT(setThumbnailPath(QUrl, QUrl)));

    connect(&thumbnailTimer, SIGNAL(timeout()), this, SLOT(updateThumbnails()));
    thumbnailTimer.setInterval(500);
    thumbnailTimer.setSingleShot(true);

    connect(&commitTimer, SIGNAL(timeout()), this, SLOT(commit()));
    commitTimer.setInterval(10000);
    commitTimer.setSingleShot(true);

    connect(&refreshTimer, SIGNAL(timeout()), this, SLOT(refreshVisibleItems()));
    refreshTimer.setInterval(0);
    refreshTimer.setSingleShot(true);

    if (openDatabase()) {
        if (!initializeEvents()) {
            createEventsTable();
            initializeEvents();
        }
        if (!initializeImages()) {
            createImagesTable();
            initializeImages();
        }
        if (!initializeRefreshActions()) {
            createRefreshActionsTable();
            initializeRefreshActions();
        }
        loadItems();
    }
}

bool SwipeEventFeedArea::openDatabase()
{
    QString directory = QDir::homePath() + DATA_DIRECTORY;
    if (!QDir::root().exists(directory)) {
        QDir::root().mkpath(directory);
    }

    QString fileName = directory + "/eventsfeed.data";
    database = QSqlDatabase::addDatabase("QSQLITE");
    database.setDatabaseName(fileName);

    bool success = hasFreeSpace(directory, REQUIRED_FREE_SPACE);
    if (success) {
        success = database.open();
        if (!success) {
            qWarning() << database.lastError().driverText() << fileName << database.lastError().databaseText();
            removeDatabaseFiles();
            success = database.open();
            qWarning() << "Unable to open database file. Recreating. Success: " << success;
        }
    } else {
        qWarning() << "Not enough free disk space available. Unable to open database.";
    }
    if (success) {
        QSqlQuery().exec("PRAGMA journal_mode=WAL");
    }
    return success;
}

// NONMATCHING: order of cold blocks and landing pads. The original has the count and sharable
// tests a second time on two of those paths.
qlonglong SwipeEventFeedArea::addItem(const QMap<QString, QVariant> &itemParameters)
{
    if (!isValid(itemParameters)) {
        return -1;
    }

    qlonglong id = ++lastId;
    QMap<QString, QVariant> parameters(itemParameters);
    normalizeParameters(parameters);

    QDateTime timestamp = parameters.value("timestamp").toDateTime();
    // Items older than everything in a full feed are dropped
    if (items.count() < MAXIMUM_ITEM_COUNT || items.begin().key() < timestamp) {
        SwipeEventFeedItemData data(id);
        data.title = parameters.value("title").toString();
        data.body = parameters.value("body").toString();
        data.footer = parameters.value("footer").toString();
        data.action = parameters.value("action").toString();
        data.url = parameters.value("url").toString();
        data.sourceName = parameters.value("sourceName").toString();
        data.sourceDisplayName = parameters.value("sourceDisplayName").toString();
        data.icon = QPair<QString, QString>(parameters.value("icon").toString(), QString());
        QList<QPair<QString, QString> > images;
        foreach (QString path, parameters.value("imageList").toStringList()) {
            if (!path.isEmpty()) {
                images.append(QPair<QString, QString>(path, QString()));
            }
        }
        data.images = images;
        data.video = parameters.value("video").toBool();

        execSQL("INSERT INTO events VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?)",
                QVariantList() << id << data.title << data.body << timestamp << data.footer << data.action << data.url << data.sourceName << data.sourceDisplayName);
        execSQL("INSERT INTO images VALUES (?, ?, ?, '', '')", QVariantList() << id << -1 << data.icon.first);

        int position = 0;
        foreach (QString path, parameters.value("imageList").toStringList()) {
            if (!path.isEmpty()) {
                execSQL("INSERT INTO images VALUES (?, ?, ?, '', ?)", QVariantList() << id << position++ << path << (data.video ? "video" : "image"));
            }
        }

        requestThumbnails(data);
        items.insertMulti(timestamp, data);
        if (items.count() > MAXIMUM_ITEM_COUNT) {
            removeItem(items.begin());
        }
        refreshTimer.start();
        return id;
    }
    return -1;
}

// NONMATCHING: another of the insert() calls gets QMap::node_create inlined. Matched in 05c0755
// with the same text.
void SwipeEventFeedArea::normalizeParameters(QMap<QString, QVariant> &parameters)
{
    // Older clients give only the application name
    if (!parameters.contains("sourceDisplayName") && parameters.contains("application")) {
        parameters.insert("sourceDisplayName", parameters.value("application"));
    }
    if (!parameters.contains("sourceName") && parameters.contains("application")) {
        parameters.insert("sourceName", parameters.value("application"));
    }

    QString sourceDisplayName = parameters.value("sourceDisplayName").toString();
    if (sourceDisplayName.length() > MAXIMUM_TEXT_LENGTH) {
        sourceDisplayName.truncate(MAXIMUM_TEXT_LENGTH);
        parameters.insert("sourceDisplayName", sourceDisplayName);
    }
    QString sourceName = parameters.value("sourceName").toString();
    if (sourceName.length() > MAXIMUM_TEXT_LENGTH) {
        sourceName.truncate(MAXIMUM_TEXT_LENGTH);
        parameters.insert("sourceName", sourceName);
    }
    QString title = parameters.value("title").toString();
    if (title.length() > MAXIMUM_TEXT_LENGTH) {
        title.truncate(MAXIMUM_TEXT_LENGTH);
        parameters.insert("title", title);
    }
    QString body = parameters.value("body").toString();
    if (body.length() > MAXIMUM_BODY_LENGTH) {
        body.truncate(MAXIMUM_BODY_LENGTH);
        parameters.insert("body", body);
    }
    QString footer = parameters.value("footer").toString();
    if (footer.length() > MAXIMUM_TEXT_LENGTH) {
        footer.truncate(MAXIMUM_TEXT_LENGTH);
        parameters.insert("footer", footer);
    }
    QVariant video = parameters.value("video");
    if (!video.isValid()) {
        parameters.insert("video", false);
    }
    QStringList images = parameters.value("imageList").toStringList();
    if (images.count() > MAXIMUM_IMAGE_COUNT) {
        images.erase(images.begin() + MAXIMUM_IMAGE_COUNT, images.end());
        parameters.insert("imageList", images);
    }
}

void SwipeEventFeedArea::removeItem(qlonglong id)
{
    for (QMap<QDateTime, SwipeEventFeedItemData>::iterator it = items.begin(); it != items.end(); ++it) {
        if (it.value().id == id) {
            removeItem(it);
            break;
        }
    }
    refreshTimer.start();
}

void SwipeEventFeedArea::removeItem(QMap<QDateTime, SwipeEventFeedItemData>::iterator it)
{
    SwipeEventFeedItemData &data = it.value();
    if (data.item) {
        disconnectItem(data.item);
        emit itemsRemoved(SwipeEventFeedItemList() << data.item);
    }
    qlonglong id = data.id;
    execSQL(QString("DELETE FROM events WHERE id=%1").arg(id));
    execSQL(QString("DELETE FROM images WHERE id=%1").arg(id));
    items.erase(it);
}

void SwipeEventFeedArea::clearAllRelatedItems(SwipeEventFeedItem *item)
{
    removeItemsBySourceName(item->sourceName());
}

void SwipeEventFeedArea::removeItemsBySourceName(const QString &sourceName)
{
    QMutableMapIterator<QDateTime, SwipeEventFeedItemData> it(items);
    SwipeEventFeedItemList removed;
    while (it.hasNext()) {
        it.next();
        if (it.value().sourceName == sourceName) {
            if (it.value().item) {
                disconnectItem(it.value().item);
                removed.append(it.value().item);
            }
            it.remove();
        }
    }
    execSQL("DELETE FROM images WHERE id IN (SELECT id FROM events WHERE sourcename=?)", QVariantList() << sourceName);
    execSQL("DELETE FROM events WHERE sourcename=?", QVariantList() << sourceName);
    emit itemsRemoved(removed);
    refreshTimer.start();
}

// NONMATCHING: operand order of the compare in QMap::findNode, here and in its own copy.
// Both match when other headers are included.
void SwipeEventFeedArea::updateItem(qlonglong id, const QMap<QString, QVariant> &parameters)
{
    SwipeEventFeedItemData *data = findItem(id);
    if (data) {
        if (parameters.contains("footer")) {
            data->footer = parameters.value("footer").toString();
            if (data->item) {
                data->item->setFooter(data->footer);
            }
            execSQL("UPDATE events SET footer=? WHERE id=?", QVariantList() << data->footer << id);
        }
        if (parameters.contains("icon")) {
            data->icon = QPair<QString, QString>(parameters.value("icon").toString(), QString());
            updateItemImages(*data);
            requestThumbnails(*data);
            execSQL("UPDATE images SET originalPath=?, thumbnailPath='' WHERE id=? AND position=-1", QVariantList() << data->icon.first << id);
        }
    }
}

void SwipeEventFeedArea::updateThumbnails()
{
    if (!thumbnailPaths.isEmpty()) {
        QMutableMapIterator<QDateTime, SwipeEventFeedItemData> it(items);
        while (it.hasNext()) {
            it.next();
            SwipeEventFeedItemData &data = it.value();
            bool changed = false;
            if (data.icon.first.startsWith("/") && thumbnailPaths.contains(data.icon.first)) {
                if (data.icon.second != thumbnailPaths[data.icon.first]) {
                    data.icon.second = thumbnailPaths[data.icon.first];
                    execSQL("UPDATE images SET thumbnailPath=? WHERE id=? AND position=-1", QVariantList() << data.icon.second << data.id);
                    changed = true;
                }
            }
            QMutableListIterator<QPair<QString, QString> > imageIt(data.images);
            for (int position = 0; imageIt.hasNext(); position++) {
                imageIt.next();
                if (imageIt.value().first.startsWith("/") && thumbnailPaths.contains(imageIt.value().first)) {
                    if (imageIt.value().second != thumbnailPaths[imageIt.value().first]) {
                        imageIt.value().second = thumbnailPaths[imageIt.value().first];
                        execSQL("UPDATE images SET thumbnailPath=? WHERE id=? AND position=?", QVariantList() << imageIt.value().second << data.id << position);
                        changed = true;
                    }
                }
            }
            if (changed) {
                updateItemImages(data);
            }
        }
        thumbnailPaths.clear();
        refreshTimer.start();
    }
}

void SwipeEventFeedArea::execSQL(const QString &statement, const QVariantList &values)
{
    if (committed) {
        committed = false;
        database.transaction();
    }
    QSqlQuery query;
    query.prepare(statement);
    foreach (const QVariant &value, values) {
        query.addBindValue(value);
    }
    query.exec();
    if (query.lastError().isValid()) {
        qWarning() << Q_FUNC_INFO << statement << values << query.lastError();
    }
    commitTimer.start();
}

// NONMATCHING: operand order of the two compares in the padding loop
void SwipeEventFeedArea::loadItems()
{
    if (events && images) {
        selectAll();

        int eventCount = events->rowCount();
        for (int i = 0; i < eventCount; i++) {
            QSqlRecord record = events->record(i);
            SwipeEventFeedItemData data(record.value(eventIdField).toLongLong());
            data.title = record.value(titleField).toString();
            data.body = record.value(bodyField).toString();
            data.footer = record.value(footerField).toString();
            data.action = record.value(actionField).toString();
            data.url = record.value(urlField).toString();
            data.sourceName = record.value(sourceNameField).toString();
            data.sourceDisplayName = record.value(sourceDisplayNameField).toString();
            QDateTime timestamp = record.value(timestampField).toDateTime();
            items.insertMulti(timestamp, data);
            lastId = qMax(lastId, data.id);
        }

        for (int i = 0; i < images->rowCount(); i++) {
            QSqlRecord record = images->record(i);
            qlonglong id = record.value(imageIdField).toLongLong();
            SwipeEventFeedItemData *data = findItem(id);
            if (!data) {
                continue;
            }
            int position = record.value(positionField).toInt();
            QString originalPath = record.value(originalPathField).toString();
            QString thumbnailPath = record.value(thumbnailPathField).toString();
            if (position == -1) {
                data->icon = QPair<QString, QString>(originalPath, thumbnailPath);
            } else {
                while (data->images.count() < position + 1) {
                    data->images.append(QPair<QString, QString>(originalPath, thumbnailPath));
                }
                if (record.value(typeField).toString() == "video") {
                    data->video = true;
                }
            }
        }

        foreach (const SwipeEventFeedItemData &data, items) {
            requestThumbnails(data);
        }

        refreshActions->select();
        fetchAll(refreshActions);
        QSet<QString> actions;
        for (int i = 0; i < refreshActions->rowCount(); i++) {
            QSqlRecord record = refreshActions->record(i);
            QString action = record.value(refreshActionField).toString();
            actions.insert(action);
        }
        model()->setRefreshActions(actions);
    }
}

SwipeEventFeedArea::~SwipeEventFeedArea()
{
    if (!committed) {
        database.commit();
    }
    foreach (const SwipeEventFeedItemData &data, items) {
        delete data.item;
    }
    delete thumbnailer;
}

// NONMATCHING: operand order of the compare in the foreach loop
int SwipeEventFeedArea::itemCount() const
{
    int count = 0;
    foreach (const SwipeEventFeedItemData &data, items) {
        count += data.item ? 1 : 0;
    }
    return count;
}

SwipeEventFeedItemData *SwipeEventFeedArea::findItem(qlonglong id)
{
    QMutableMapIterator<QDateTime, SwipeEventFeedItemData> it(items);
    while (it.hasNext()) {
        it.next();
        if (it.value().id == id) {
            return &it.value();
        }
    }
    return NULL;
}

bool SwipeEventFeedArea::restoreItems()
{
    refreshVisibleItems();
    return true;
}

// NONMATCHING: the address of removed is kept in a register instead of computed at each use
void SwipeEventFeedArea::refreshVisibleItems()
{
    if (processingEnabled) {
        QMutableMapIterator<QDateTime, SwipeEventFeedItemData> it(items);
        it.toBack();
        SwipeEventFeedItemList added;
        SwipeEventFeedItemList removed;
        // Only the newest item is shown on the first round
        int limit = refreshTimer.interval() == 0 ? 1 : VISIBLE_ITEMS_PER_REFRESH;
        int visible = 0;
        while (it.hasPrevious() && added.count() < limit) {
            it.previous();
            SwipeEventFeedItemData &data = it.value();
            if (data.item) {
                if (visible < model()->maximumFeedItemCount()) {
                    visible++;
                } else {
                    disconnectItem(data.item);
                    removed.append(data.item);
                    data.item = NULL;
                }
            } else if (visible < model()->maximumFeedItemCount() && !needsThumbnails(data)) {
                SwipeEventFeedItem *item = createItem(it.key(), data);
                added.append(item);
                visible++;
            }
        }
        if (removed.count() > 0) {
            emit itemsRemoved(removed);
        }
        if (added.count() > 0) {
            emit itemsAdded(added);
        }
        if (added.isEmpty() || !it.hasPrevious()) {
            refreshTimer.setInterval(500);
        } else {
            refreshTimer.start();
        }
    }
}

void SwipeEventFeedArea::setThumbnailPath(const QUrl &fileUri, const QUrl &thumbnailUri)
{
    QString path = fileUri.toString(QUrl::RemoveScheme | QUrl::RemoveAuthority);
    thumbnailPaths[path] = thumbnailUri.encodedPath();
    thumbnailTimer.start();
}

void SwipeEventFeedArea::removeDatabaseFiles()
{
    QDir::root().remove(QDir::homePath() + DATA_DIRECTORY + "/eventsfeed.data-shm");
    QDir::root().remove(QDir::homePath() + DATA_DIRECTORY + "/eventsfeed.data-wal");
    QDir::root().remove(QDir::homePath() + DATA_DIRECTORY + "/eventsfeed.data");
}

SwipeEventFeedItem *SwipeEventFeedArea::createItem(QDateTime timestamp, SwipeEventFeedItemData &data)
{
    data.item = new SwipeEventFeedItem;
    data.item->setTitle(data.title);
    data.item->setBody(data.body);
    data.item->setTimestamp(timestamp);
    data.item->setFooter(data.footer);
    data.item->setAction(data.action);
    data.item->setUrl(data.url);
    data.item->setSourceName(data.sourceName);
    data.item->setSourceDisplayName(data.sourceDisplayName);
    updateItemImages(data);
    connectItem(data.item);
    return data.item;
}

void SwipeEventFeedArea::updateItemImages(SwipeEventFeedItemData &data)
{
    if (data.item) {
        if (data.icon.first.startsWith("/")) {
            if (!data.icon.second.isEmpty()) {
                data.item->setIcon(data.icon.second);
            }
        } else {
            data.item->setIcon(data.icon.first);
        }

        SwipeEventFeedItemModel::ImageItemList imageList;
        QString type = data.video ? "video" : "image";
        QListIterator<QPair<QString, QString> > it(data.images);
        while (it.hasNext()) {
            const QPair<QString, QString> &image = it.next();
            if (image.first.isEmpty()) {
                continue;
            }
            if (image.first.startsWith("/")) {
                if (!image.second.isEmpty()) {
                    imageList.append(SwipeEventFeedItemModel::ImageItem(image.second, type));
                } else {
                    imageList.append(SwipeEventFeedItemModel::ImageItem("", type));
                }
            } else {
                imageList.append(SwipeEventFeedItemModel::ImageItem(image.first, type));
            }
        }
        data.item->setImageList(imageList);
    }
}

void SwipeEventFeedArea::requestThumbnails(const SwipeEventFeedItemData &data)
{
    if (data.icon.second.isEmpty() && data.icon.first.startsWith("/")) {
        requestThumbnails(QStringList() << data.icon.first, "common");
    }

    QStringList paths;
    QListIterator<QPair<QString, QString> > it(data.images);
    while (it.hasNext()) {
        const QPair<QString, QString> &image = it.next();
        if (image.second.isEmpty() && image.first.startsWith("/")) {
            paths.append(image.first);
        }
    }
    if (!paths.isEmpty()) {
        requestThumbnails(paths, data.video ? "video-grid" : "grid");
    }
}

bool SwipeEventFeedArea::needsThumbnails(const SwipeEventFeedItemData &data)
{
    if (data.icon.second.isEmpty() && data.icon.first.startsWith("/")) {
        return true;
    }
    QListIterator<QPair<QString, QString> > it(data.images);
    while (it.hasNext()) {
        const QPair<QString, QString> &image = it.next();
        if (image.second.isEmpty() && image.first.startsWith("/")) {
            return true;
        }
    }
    return false;
}

void SwipeEventFeedArea::requestThumbnails(const QStringList &paths, const QString &flavor)
{
    QList<QUrl> uris;
    QStringList mimeTypes;
    foreach (const QString &path, paths) {
        if (path.startsWith("/")) {
            QUrl uri("file://" + path);
            uris.append(uri);
            mimeTypes.append(mimeType(path));
        }
    }
    if (!uris.isEmpty()) {
        thumbnailer->request(uris, mimeTypes, false, flavor);
    }
}

QString SwipeEventFeedArea::mimeType(const QString &path)
{
    static QHash<QString, QString> mimeTypes;
    if (mimeTypes.isEmpty()) {
        mimeTypes.insert(".jpeg", "image/jpeg");
        mimeTypes.insert(".jpg", "image/jpeg");
        mimeTypes.insert(".gif", "image/gif");
        mimeTypes.insert(".png", "image/png");
        mimeTypes.insert(".bmp", "image/bmp");
        mimeTypes.insert(".tif", "image/tiff");
        mimeTypes.insert(".tiff", "image/tiff");
    }
    foreach (const QString &extension, mimeTypes.keys()) {
        if (path.endsWith(extension, Qt::CaseInsensitive)) {
            return mimeTypes[extension];
        }
    }
    foreach (const QString &extension, mimeTypes.keys()) {
        if (path.contains(extension, Qt::CaseInsensitive)) {
            return mimeTypes[extension];
        }
    }
    return "application/octet-stream";
}

bool SwipeEventFeedArea::isValid(const QMap<QString, QVariant> &parameters)
{
    return parameters.contains("icon") && parameters.contains("title") && parameters.contains("timestamp") &&
           ((parameters.contains("sourceName") && parameters.contains("sourceDisplayName")) || parameters.contains("application"));
}

bool SwipeEventFeedArea::createRefreshActionsTable()
{
    if (!database.isOpen()) {
        return false;
    }
    QSqlQuery().exec("DROP TABLE refreshActions");
    return QSqlQuery().exec("CREATE TABLE refreshActions (action TEXT, PRIMARY KEY(action))");
}

bool SwipeEventFeedArea::createEventsTable()
{
    if (!database.isOpen()) {
        return false;
    }
    QSqlQuery().exec("DROP TABLE events");
    return QSqlQuery().exec("CREATE TABLE events (id INTEGER PRIMARY KEY, title TEXT, body TEXT, timestamp TEXT, footer TEXT, action TEXT, url TEXT, sourceName TEXT, sourceDisplayName TEXT)");
}

bool SwipeEventFeedArea::createImagesTable()
{
    if (!database.isOpen()) {
        return false;
    }
    QSqlQuery().exec("DROP TABLE images");
    return QSqlQuery().exec("CREATE TABLE images (id INTEGER, position INTEGER, originalPath TEXT, thumbnailPath TEXT, type TEXT, PRIMARY KEY(id, position))");
}

bool SwipeEventFeedArea::initializeEvents()
{
    events = new QSqlTableModel(this, database);
    events->setTable("events");
    events->setEditStrategy(QSqlTableModel::OnManualSubmit);
    eventIdField = events->fieldIndex("id");
    titleField = events->fieldIndex("title");
    bodyField = events->fieldIndex("body");
    timestampField = events->fieldIndex("timestamp");
    footerField = events->fieldIndex("footer");
    actionField = events->fieldIndex("action");
    urlField = events->fieldIndex("url");
    sourceDisplayNameField = events->fieldIndex("sourceDisplayName");
    sourceNameField = events->fieldIndex("sourceName");
    if (eventIdField == -1 || titleField == -1 || bodyField == -1 || timestampField == -1 || footerField == -1 ||
        actionField == -1 || urlField == -1 || sourceDisplayNameField == -1 || sourceNameField == -1) {
        delete events;
        events = NULL;
        return false;
    }
    return true;
}

bool SwipeEventFeedArea::initializeImages()
{
    images = new QSqlTableModel(this, database);
    images->setTable("images");
    images->setEditStrategy(QSqlTableModel::OnManualSubmit);
    imageIdField = images->fieldIndex("id");
    positionField = images->fieldIndex("position");
    originalPathField = images->fieldIndex("originalPath");
    thumbnailPathField = images->fieldIndex("thumbnailPath");
    typeField = images->fieldIndex("type");
    if (imageIdField == -1 || positionField == -1 || originalPathField == -1 || thumbnailPathField == -1 || typeField == -1) {
        delete images;
        images = NULL;
        return false;
    }
    return true;
}

bool SwipeEventFeedArea::initializeRefreshActions()
{
    refreshActions = new QSqlTableModel(this, database);
    refreshActions->setTable("refreshActions");
    refreshActionField = refreshActions->fieldIndex("action");
    bool valid = refreshActionField != -1;
    if (!valid) {
        delete refreshActions;
        refreshActions = NULL;
    }
    return valid;
}

void SwipeEventFeedArea::selectAll()
{
    events->setSort(timestampField, Qt::DescendingOrder);
    events->select();
    fetchAll(events);

    // The filter is the only way to order by two columns
    images->setFilter("1=1 ORDER BY id ASC, position ASC");
    images->select();
    fetchAll(images);
}

void SwipeEventFeedArea::addRefreshAction(const QString &action)
{
    QSet<QString> actions = model()->refreshActions();
    if (!actions.contains(action)) {
        if (refreshActions) {
            QSqlRecord record = refreshActions->record();
            record.setValue(refreshActionField, action);
            refreshActions->insertRecord(-1, record);
        }
        actions.insert(action);
        model()->setRefreshActions(actions);
    }
}

bool SwipeEventFeedArea::hasFreeSpace(const QString &path, unsigned int kilobytes)
{
    struct statfs status;
    int result = statfs(path.toUtf8().data(), &status);
    return result != -1 && status.f_bsize * status.f_bavail / 1024 > kilobytes;
}

void SwipeEventFeedArea::commit()
{
    if (!committed && processingEnabled) {
        database.commit();
        committed = true;
    }
}

void SwipeEventFeedArea::connectItem(SwipeEventFeedItem *item)
{
    connect(item, SIGNAL(clearRelatedItemsRequested(SwipeEventFeedItem*)), this, SLOT(clearAllRelatedItems(SwipeEventFeedItem*)));
}

void SwipeEventFeedArea::disconnectItem(SwipeEventFeedItem *item)
{
    disconnect(item, NULL, this, NULL);
}

void SwipeEventFeedArea::retranslateUi()
{
    emit retranslateUiRequested();
}

void SwipeEventFeedArea::registerPanningState(bool panning)
{
    this->panning = panning;
    updateProcessingEnabledStatus();
}

void SwipeEventFeedArea::updateProcessingEnabledStatus()
{
    if (displayState->get() == MeeGo::QmDisplayState::Off || (MainWindow::instance()->isOnDisplay() && !panning)) {
        processingEnabled = true;
        commitTimer.start();
        refreshTimer.start();
    } else {
        processingEnabled = false;
    }
}

void SwipeEventFeedArea::fetchAll(QSqlTableModel *model)
{
    while (model->canFetchMore()) {
        model->fetchMore();
    }
}
