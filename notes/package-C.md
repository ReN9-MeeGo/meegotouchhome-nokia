# Package C: switcher, close button, desktop view

Every function of the seven units matches (quickreport, 252 functions). No NONMATCHING functions.

| unit | bytes | functions | matched | derived from |
|---|---|---|---|---|
| swipeswitcherbutton | 1944 | 22 | 100 % | own code, SwitcherButton 1.3.2 |
| swipeclosebuttonview | 2284 | 15 | 100 % | none |
| pathtransformlayoutanimation | 4240 | 25 | 100 % | TransformLayoutAnimation 1.3.2 |
| swipeswitcher | 8276 | 38 | 100 % | Switcher 1.3.2, loosely |
| swipeswitcherbuttonview | 11172 | 42 | 100 % | SwitcherButtonView 1.3.2 |
| swipeswitcherview | 21656 | 60 | 100 % | SwitcherViewBase and SwitcherView 1.3.2 |
| swipedesktopview | 20540 | 50 | 100 % | DesktopView 1.3.2 |

Only in ours: `QString::~QString()` and the ExternalRefCountData destructors in some units. The
linker folds these weak functions with the copy of another unit.

## New tools

- `tools/lsda.py UNIT [substr]`: compares the exception call-site tables. Equal code can still have
  a different try block, quickreport does not see that. All seven units are equal. The lines
  `T.clone0 no table in ours` come from the clone name and are no difference.
- `tools/order.py UNIT...`: compares the order of the functions with the target. gcc emits them in
  reverse source order, so the source has the highest address first.

## Open

- swipedesktopview: drawBackground() and removeExtension() are emitted after the destructors, in the
  original before setViewProperty() and before orientationAngle(). The QList<SwipePage *> and
  QList<int> instances are swapped too. Moving functions, other includes and `<<` for append() do
  not change it. The code is equal. The other six units have the order of the original.
- swipeswitcherview.h `unused4c`: no use found in this unit.

## Settled

- SwipeSwitcherButtonModel::State 2 is a closed button.
- swipedesktopview.h: the quick launch bar window is a QGraphicsView, not an MWindow.
- swipeswitcherview.h: animatingButtonCloseSet holds QSharedPointer<SwitcherButton>.
- The map from the _MEEGOTOUCH_DESKTOP_VIEW value to the page has a long key and an unsigned value.
  QMap<long, int> does not match handleXEvent(). An enum value would match as well.
- -fno-strict-overflow: SwipeSwitcherView::removeButton() differs with -fstrict-overflow, the other
  units with signed loops are the same with both.
- BENCHMARKS_ON: no evidence here. SwipeDesktopView has none of the benchmark slots of DesktopView.

## Guesses

- All names of members, of functions that are neither virtual nor slots, of static variables and of
  the enumerators Hidden and Closed.
- `#include <MApplication>` in swipeswitcherview.cpp: with <QApplication> the operands of one add in
  closeButtonsFromEndOfLayoutUntil() are swapped. Other includes have the same effect, so this is
  not proof of the original include.
- The //% texts of the translations in swipeswitcherview.cpp are invented, only the ids are known.

## Odd but original

- PathTransformAnimation: the constructor does not initialise startDelay.
- SwipeSwitcherButtonView reads a property as XA_ATOM and then tests for XA_CARDINAL.

## Gotchas

- Include Qt and M headers before the own headers, X11 defines None, Status and others.
- A nested `if` and `&&` give different block layout and registers. Try both, and both branch orders.
- QMap::insert() and operator[] differ. A value() argument that is reloaded in the loop means that the
  key type is the type of the argument.
- A few operand orders depend on how many declarations come before the function.
