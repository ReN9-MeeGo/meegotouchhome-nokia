// Rebuilt from /usr/bin/meventfeedtool. Not in the binary, so guessed: the names of the
// variables and of usage() and parseArguments().
#include <QCoreApplication>
#include <QDateTime>
#include <QStringList>
#include <QUrl>
#include <iostream>
#include <getopt.h>
#include <meventfeed.h>

static QString title;
static QString body;
static QString footer;
static QString icon;
static QStringList images;
static QDateTime timestamp;
static QUrl url;
static QString sourceName;
static QString sourceDisplayName;
static QString removeBySource;
static QString removeId;
static bool video = false;

static struct option longOptions[] = {
    {"title", 1, 0, 't'},
    {"body", 1, 0, 'b'},
    {"footer", 1, 0, 'f'},
    {"icon", 1, 0, 'n'},
    {"image", 1, 0, 'i'},
    {"timestamp", 1, 0, 's'},
    {"video", 0, 0, 'v'},
    {"url", 1, 0, 'u'},
    {"sourceName", 1, 0, 'o'},
    {"sourceDisplayName", 1, 0, 'O'},
    {"removeBySource", 1, 0, 'R'},
    {"remove", 1, 0, 'r'},
    {0, 0, 0, 0}
};

// NONMATCHING: the original has operator<< inlined for "Usage: " only (2 instructions more).
int usage(const char *program)
{
    std::cerr << "Usage: " << program << " [OPTION]... [ARG...]" << std::endl;
    std::cerr << "A tool to manage events in the MeegoTouch Home events feed screen." << std::endl;
    std::cerr << "  -h, --help            show this help message and exit" << std::endl;
    std::cerr << "  -t TITLE, --title=TITLE" << std::endl;
    std::cerr << "                        Event author." << std::endl;
    std::cerr << "  -b TEXT, --body=TEXT  Event body text." << std::endl;
    std::cerr << "  -f TEXT, --footer=TEXT" << std::endl;
    std::cerr << "                        Event footer text." << std::endl;
    std::cerr << "  -n ICON, --icon=ICON  Event icon theme id or an absolute path to an image" << std::endl;
    std::cerr << "                        file." << std::endl;
    std::cerr << "  -i IMAGE, --image=IMAGE" << std::endl;
    std::cerr << "                        Theme image id or an absolute path to an image file." << std::endl;
    std::cerr << "                        Specify multiple times to add multiple images to the" << std::endl;
    std::cerr << "                        event feed item." << std::endl;
    std::cerr << "  -s TIMESTAMP, --timestamp=TIMESTAMP" << std::endl;
    std::cerr << "                        Timestamp as a string in the form \"yyyy-mm-dd" << std::endl;
    std::cerr << "                        hh:mm:ss\"" << std::endl;
    std::cerr << "  -v, --video           Flag this event feed item as event with video content." << std::endl;
    std::cerr << "  -u URL, --url=URL     Event URL." << std::endl;
    std::cerr << "  -o SOURCENAME, --sourceName=SOURCENAME" << std::endl;
    std::cerr << "                        Event source name." << std::endl;
    std::cerr << "  -O SOURCEDISPLAYNAME, --sourceDisplayName=SOURCEDISPLAYNAME" << std::endl;
    std::cerr << "                        Localized event source name displayed for the user." << std::endl;
    std::cerr << "  -R REMOVEBYSOURCE, --removeBySource=REMOVEBYSOURCE" << std::endl;
    std::cerr << "                        Remove items by source name." << std::endl;
    std::cerr << "  -r ID, --remove=ID" << std::endl;
    std::cerr << "                        Remove an item by id." << std::endl;
    return -1;
}

int parseArguments(int argc, char **argv)
{
    while (true) {
        int index = 0;
        int c = getopt_long(argc, argv, "t:b:f:n:i:s:vu:o:O:R:r:", longOptions, &index);
        if (c == -1)
            break;
        switch (c) {
        case 't':
            title = optarg;
            break;
        case 'b':
            body = optarg;
            break;
        case 'f':
            footer = optarg;
            break;
        case 'n':
            icon = optarg;
            break;
        case 'i':
            images.append(optarg);
            break;
        case 's':
            timestamp = QDateTime::fromString(optarg, "yyyy'-'MM'-'dd' 'HH':'mm':'ss");
            break;
        case 'v':
            video = true;
            break;
        case 'u':
            url = QString(optarg);
            break;
        case 'o':
            sourceName = optarg;
            break;
        case 'O':
            sourceDisplayName = optarg;
            break;
        case 'R':
            removeBySource = optarg;
            break;
        case 'r':
            removeId = optarg;
            break;
        }
    }

    if (removeBySource.isEmpty() && removeId.isEmpty()
        && (icon.isEmpty() || title.isEmpty() || !timestamp.isValid() || sourceName.isEmpty()
            || sourceDisplayName.isEmpty()))
        return usage(argv[0]);
    return 0;
}

int main(int argc, char **argv)
{
    QCoreApplication app(argc, argv);
    int result = parseArguments(argc, argv);
    if (result == 0) {
        MEventFeed *feed = MEventFeed::instance();
        if (!removeBySource.isEmpty()) {
            feed->removeItemsBySourceName(removeBySource);
        } else if (!removeId.isEmpty()) {
            bool ok = false;
            qlonglong id = removeId.toLongLong(&ok);
            if (ok)
                feed->removeItem(id);
            else
                usage(argv[0]);
        } else {
            result = feed->addItem(icon, title, body, images, timestamp, footer, video, url,
                                   sourceName, sourceDisplayName);
        }
    }
    return result;
}
