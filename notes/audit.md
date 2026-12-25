# Audit of the seven non-matching functions

All seven are in src/swipeeventfeedarea.cpp. No behaviour difference was found.

`tools/bisim.py` runs the original and our function side by side with symbolic values. At every
call, return and unknown condition it compares the call target, arguments, memory writes and
stack objects. Loops run to a fixpoint and landing pads are followed, so a clean run covers all paths.

| function | words, target / ours | emulator blocks, best run | verdict |
|---|---|---|---|
| refreshVisibleItems | 225 / 227 | 35/35 | equal |
| itemCount | 54 / 54 | 10/10 | equal |
| loadItems | 1161 / 1161 | 67/100 | equal |
| updateItem | 595 / 594 | 82/84 | equal |
| normalizeParameters | 2164 / 2160 | 295/367 | equal |
| addItem | 2403 / 2396 | 212/306 | equal |
| findNode | 38 / 38 | 10/10 | equal |

bisim.py reaches every word of both sides. The emulator never runs landing pads.

- itemCount: the two values are equal where the other one is stored.
- addItem: both repeated tests have a known result on the two cold paths.

## What the proof assumes

- Called functions behave the same in both programs.
- The first word of a stack object is compared. `-s` and `-q` compare whole QVariants and
  SwipeEventFeedItemData; used for updateItem, loadItems, normalizeParameters and addItem.
- normalizeParameters needs `-i` for QMap::node_create, which is inlined at another call.
- bisim.py was written for this audit. It was tested only as below.

## Detection

- Seven broken variants in source, one constant, branch or call order each: bisim.py reports all.
  The emulator was run on three of these functions. It shows them only as more `u` runs, not as a plain
  DIFF: itemCount 533 against 0, updateItem 66 against 2, refreshVisibleItems 93 against 0.
- Changed instructions (`-mN`): 165 tried, every word of the two small functions and a
  sample (6 to 21) of each of the other five. 149 reported, 10 judged equal, 6 gave no result (timeout or
  error). The 10 were read: dead stores, a second copy of the same pointer, bits overwritten
  before use, and frame sizes, which bisim.py does not check.
- The emulator is noisy for this non-PIC program. Runs with a random pointer into the image are
  marked `0`, tiny or unaligned pointers `u`. Known equal functions show these marks too.
  One unmarked DIFF, in normalizeParameters, was a map walk through the .data of the two images.

## Tables and data

- Exception tables (`tools/lsda.py`, 146 units with moc and gen): equal, except in refreshVisibleItems,
  updateItem, normalizeParameters and addItem, where the code moved. bisim.py covers those.
- Unwind data of 2609 functions: equal.
- 146 references to unnamed data: each maps to one object on our side. In swipeeventfeedarea they are
  g_WidgetCreator, __dso_handle, mimeTypes, DATA_DIRECTORY and a __PRETTY_FUNCTION__ string.

## meventfeedtool

usage() was not equivalent: the original prints an empty line after the description. Fixed, all
functions and .rodata match now.

## Matching

With another include order updateItem and findNode match and only the C1 constructor is lost: one
nop before its literal pool. Our constructor starts 0x24 bytes early, 0 instead of 4 mod 8, which is
what addItem, normalizeParameters and refreshVisibleItems are short together. So it probably matches
once addItem does (7 words short, the only odd one); not tested. The order found:

    <QDir> <QSqlDatabase> <QList> "mainwindow.h" <QCoreApplication> <QStringList> <QDesktopServices>
    <QSqlError> <QSqlQuery> <QSqlRecord> <QSqlTableModel> <QVariant> <MApplication> <QDebug> <sys/vfs.h>
    <QApplication> <qmdisplaystate.h> <thumbnailer.h> <MWidgetCreator>

27 other spellings of the statements in the five remaining functions did not match any of them.
