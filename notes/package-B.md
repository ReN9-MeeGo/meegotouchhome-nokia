# Package B: launcher

Every function of the 14 units matches (quickreport, 400 functions). No NONMATCHING functions.
The exception tables are equal too (`tools/lsda.py` of package C).

| unit | bytes | functions | matched | derived from |
|---|---|---|---|---|
| swipelauncherview | 8808 | 27 | 100 % | LauncherView 1.3.2, loosely |
| swipelauncher | 29068 | 58 | 100 % | Launcher 1.3.2, loosely |
| swipelauncherpage | 26992 | 68 | 100 % | LauncherPage 1.3.2, loosely |
| swipelauncherpageview | 19420 | 46 | 100 % | LauncherPageView 1.3.2, loosely |
| swipelauncherbutton | 5464 | 36 | 100 % | none |
| swipelauncherbuttonview | 9128 | 36 | 100 % | LauncherButtonView 1.3.2, loosely |
| swipelauncherfolderbutton | 3200 | 23 | 100 % | none |
| swipelauncherfolderbuttonview | 3324 | 15 | 100 % | none |
| swipelauncherlayoutanimation | 3880 | 20 | 100 % | none |
| swipelauncherfoldercontainer | 12652 | 38 | 100 % | none |
| widgetscaleanimation | 1772 | 10 | 100 % | none |
| backupservice | 268 | 9 | 100 % | done before |
| backupserviceadaptor | 364 | 9 | 100 % | done before |
| itemtransformanchor | 444 | 5 | 100 % | done before |

"Only in ours" rows in quickreport are weak template instances that the linker took from another unit.

## Settled

- SwipeLauncher::folderPages is a `QMap<QString, int>`: directory entry to page index. The first
  headers had a map to pages.
- SwipeLauncher clears an empty page instead of removing it, because folders refer to pages by index.
- SwipeLauncherLayoutAnimation::AnimationItem is a value type of 0x18 bytes in a QList.
- SwipeLauncherFolderContainer::folderPage() returns `QSharedPointer<LauncherPage>`. With
  SwipeLauncherPage two functions of the page view do not match.
- SwipeLauncherPage::startDrag() takes the button by value: startDragOnMainPage() makes a copy.
- SwipeLauncherPageView 0x54 and 0x58 are two qreal positions, not a QSizeF.
- The itemChange slots of SwipeLauncherButton, SwipeLauncherFolderButton and SwipeLauncherPage
  differed in vtcheck by thunk names only. vtcheck reports no difference now.

## Guesses

- Names of all functions that are neither virtual nor slots nor signals, and const on them.
- Names of members, locals, static variables and constants (POSITION_INDICATOR_BUTTON_COUNT,
  DRAG_PAN_INTERVAL, INSTALL_UI_NAME, INSTALL_UI_CLASS).
- Enumerators of SwipeLauncherButtonModel::EditModeState and VisualModeState, named after the
  style modes. SwipeLauncherLayoutAnimation::setInitialDelay (virtual, but the name is not known).
- The setters behind the style properties of buttonstyle and widgetscaleanimationstyle.
- `using MStyleContainer::currentMode` in SwipeLauncherButtonStyleContainer and
  `friend class SwipeLauncherPageView` in SwipeLauncherPage: some access is needed, how is unknown.
- The //% texts of the translations are invented, only the ids are known.

## Open

- `tools/order.py`: swipelauncher, swipelauncherpage, swipelauncherbuttonview,
  swipelauncherlayoutanimation and swipelauncherfoldercontainer emit some functions in another order
  than the original. The code is equal. Putting the source of layoutanimation, foldercontainer and
  page in reverse address order did not change it.

## Odd things in the original, kept

- SwipeLauncher::updatePagesFromDataStore() replaces page 0 also when the page list is empty.
- SwipeLauncher::windowOnTopOfOwnWindow() leaves edit mode only if the window has neither the
  notification nor the input window type, and is not the package installer.

## Gotchas

- gcc 4.4 has an inlining budget for the whole unit. A change in one function can make another one
  differ (swipelauncher: `pages.size()` for `count()` in removeEmptyPages() changes
  `QMap<QString, int>::remove()`). Look at all functions after each change, not only at the one in work.
- `if (a && b)` and nested ifs, `if (!x.isNull())` and `if (x)`, operand order of a pointer `==`,
  and which branch comes first change the code.
- A wrong template argument of a returned QSharedPointer changes the registers of the whole caller.
- `QSharedPointer<X>(NULL)` stores the value first, `QSharedPointer<X>()` the counter first.
- X11 headers (swipelauncher.h, homewindowmonitor.h, windowinfo.h) go after the Qt headers.
