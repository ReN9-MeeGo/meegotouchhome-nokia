# Package D: notifications, status indicators, application, main

Every function of the 11 units matches (quickreport, 220 functions). No NONMATCHING functions.

| unit | bytes | functions | matched | derived from |
|---|---|---|---|---|
| main | 504 | 4 | 100 % | home `src/home/main.cpp` (HEAD) |
| notificationareasink | 19476 | 62 | 100 % | system-ui 1b2d526 |
| notificationarea | 4732 | 24 | 100 % | system-ui 5b17c3b |
| notificationareaview | 7396 | 19 | 100 % | system-ui 1c0a3c5, loosely |
| widgetnotificationsink | 4064 | 10 | 100 % | system-ui 57d6ad9 |
| swipehomeapplication | 2000 | 11 | 100 % | own code, licence header of homeapplication.cpp 1.3.2 |
| simapplication | 2216 | 11 | 100 % | none |
| statusindicator | 7296 | 50 | 100 % | system-ui 995e5bd, reduced |
| statusindicatorlabelview | 1972 | 13 | 100 % | home 8797061 and system-ui 19f0b1b |
| imageblur | 1496 | 2 | 100 % | none |
| notificationarealayoutanimation | 1676 | 14 | 100 % | none |

## Settled

- imageblur.h: `void blurImage(const QImage &source, QImage &result, int radius, const QColor &color)`
  (7aacc) and `QImage blurredImage(const QImage &source, int radius, const QColor &color)` (7b030).
  The types are from the code, the names are guesses.
- SwipeHomeApplication has a `QSet<QObject *>` (node size 0xc), not a QHash with bool.
- WidgetNotificationSink's three property names are `const char *` variables in .data
  (c80bc userRemovable, c80c0 notificationId, c80c4 groupId). Its constructor is implicit.
- `-fno-strict-overflow`: see target.md.

## Guesses

- Names of all functions that are not virtual, not slots and not in the ancestor:
  - main: handleQuitSignal, installQuitSignalHandlers, restoreQuitSignalHandlers
  - SwipeHomeApplication::loadTranslations, StatusIndicator::setStyleNameAndUpdate,
    createContextItem, hasValue, NotificationArea::bannerCount, isNewerBanner
  - NotificationAreaView::startClearAllAnimation, updateClearButton, removeHeaderIfEmpty
  - WidgetNotificationSink::createInfoBanner(const Notification &)
  - private helpers of NotificationAreaSink that the ancestor does not have
- const on hasValue, bannerCount and infoBannerTitleText/SubtitleText.
- Member and local names, and the names of the D-Bus constants in notificationareasink.cpp.

## Odd things in the original, kept

- restoreQuitSignalHandlers is never called.
- NotificationAreaSink::clearSink calls removeNotification(groupId) before removeGroup(groupId).
- NotificationAreaView::updateData removes banners while counting up, so it skips the banner
  that follows a removed one.

## Gotchas

- `a && b` and nested ifs give different register allocation (removeHeaderIfEmpty,
  NotificationAreaLayoutAnimation::setItemGeometry). Operand order of a pointer `==` matters too.
- A named iterator or key list instead of a temporary changes stack slots and destructor order
  (NotificationArea::addNotification, NotificationAreaSink::notificationBannerDestroyed).
- blurImage: the in-range case has to be the `if` branch, the zero case the `else`.
- Our objects of some units have extra weak functions (`QString::~QString()`,
  `QList<const char *>` helpers). The linker kept another unit's copy in the original.
