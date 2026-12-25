# meegotouchhome: target facts, tools, work packages

`target/meegotouchhome` (gitignored) is /usr/bin/meegotouchhome from meegotouchhome-nokia
1.3.3-1+0m8 (PR1.3), md5 f1baf59a510e9896e74ee4e5b7cde63c. It is a stripped ET_EXEC, prelinked,
base 0x8000, not PIC. .text is 0x25398 + 0x76768 (485224 bytes).

## Start here (writers)

    make target                                  # the original -> build/target/<unit>.o
    make -j3                                     # our units -> build/base/
    python3 tools/quickreport.py -v =<unit>      # functions: match / differs / missing
    python3 tools/fdiff.py <unit> <name>         # instruction diff, original | ours
    less decomp/<unit>.txt                       # the whole unit, decompiled
    python3 tools/dfn.py 38720                   # one decompiled function
    python3 tools/cdis.py <unit> <name|addr>     # short symbolic listing (-b: our side)

Steps for a unit: read the ancestor (table below), write src/<unit>.cpp, build it, name what is
still `FUN_`: `tools/pairnames.py <unit> --apply`, or by hand
`echo '38720 _ZN4Date10updateDateEv' | python3 tools/setnames.py`. Then `make rescan`.
An unnamed callee shows up as a difference in every caller, so name first.

`quickreport.py` counts a function as equal only if the instruction words, call targets, strings
and named data are equal. `FUN_`/`DAT_` names that are still open are reported apart.

## Reading the decompiled text

- `this->name` comes from the headers in src/ (tools/members.json, written by layoutcheck.py).
  In functions that return an object by value `param_1` is the return slot, not `this`.
- Ghidra drops many arguments of calls and all float arguments. cdis.py and fdiff.py show them.
- decomp/ is generated: after many new names run
  `tools/ghidra-remote.sh [unit regex] && python3 tools/layoutcheck.py && python3 tools/decompfix.py`
  (Ghidra runs on buildvm in ~/home-ghidra).

## Build facts, with evidence

- gcc 4.4.1 (CodeSourcery 2009q3, Madde), `-O2 -fno-omit-frame-pointer -fno-strict-overflow
  -DQT_NO_DEBUG`, exceptions on, no -fPIC. Functions that stop matching when one flag is added
  or changed (`tools/flagtest.py`, 325 functions of moc and mgen units):

  | change | functions that differ |
  |---|---|
  | none | 0 |
  | -O1 | 325 |
  | -O3 | 48 |
  | -Os | 283 |
  | -fPIC | 209 |
  | -fno-exceptions | 96 |
  | -fomit-frame-pointer | 325 |
  | -fno-strict-aliasing | 128 |
  | without QT_NO_DEBUG | 21 |
  | -fstrict-overflow, -fwrapv | 0 (no evidence either way) |
  | -fvisibility=hidden, -fvisibility-inlines-hidden | 0 (no evidence either way) |
  | -mtune=cortex-a8, -g0 | 0 |

- `-fno-strict-overflow` is needed: with `-fstrict-overflow` blurImage (imageblur) and
  CellNameStatusIndicator::cellNameChanged change. `-fwrapv` changes nothing in package D, so the
  two cannot be told apart. (flagtest.py always reports the three functions of notificationarea
  that call the renamed clone: it does not apply the objdiff-rename lines.)
- Not decided: `BENCHMARKS_ON`. SwipeEventFeedArea has a signal `benchmarkEvent(QString)`; the
  define matters only for library headers and code that test it. No unit of
  package D tests it.
- Visibility: 78 functions are exported, all of them template or inline instances. `make check-app`
  will show the difference once the app links.
- Copy relocations: 131. Library vtables, staticMetaObjects and other imported data are used
  through .dynbss; the tools name them from the relocs. Nothing in the file marks internal
  pointers, tools/exe.py infers them (aligned word whose value lies in a mapped section).
- `M_APPLICATION_NAME="meegotouchhome"`.
- moc: Nokia's moc wrote the string tables in another order than the x86-64 SDK moc. `tools/mocorder.py`
  reorders the output in the Makefile rule.
- A moc string does not tell `T` from `const T &`. The headers were settled with the copies that
  qt_metacall makes (`tools/byvalue.py`).
- Library headers: libmeegotouchhome 1.3.2 from ~/MeeGo/meegotouchhome-pr13/src/libmeegotouchhome,
  libmeegotouch 0.25.10 from ~/MeeGo/meegotouchhome-pr13/match/meegotouch, the rest from the SDK.
  include/compat/ holds what no SDK header declares, marked PROVISIONAL.
- NEEDED (tools/needed.txt) has 25 libraries. libX11 is there after libc; a trial link of the
  units so far leaves it out, everything else has the same order.

## TU split

.text is crt code (0x25398), the sources in link order (0x25444), mgen data (0x7ef88), moc
(0x92960 to 0x9ba1c). gcc 4.4.1 emits the functions of a TU in about reverse source order. A
template or inline instance is in the first unit that uses it, so our objects have extra instances
("only in ours" in quickreport); that is no difference.

tools/unitfix.json holds the start of each source unit, placed by hand from class and
static-init boundaries. Less certain: swipeeventfeeditemview (0x42dd4, could be 0x42e5c). `imageblur` is
an invented unit name for two functions without a class (0x7aacc, 0x7b030): a drop shadow
from a QImage with a radius and a QColor, called from swipelauncherbuttonview and
swipeswitcherbuttonview.

2664 functions, 146 units: 44 sources, 31 mgen, 71 moc. `make target` leaves 0 unknown relocations.

## Headers

Every class has a header with `// sizeof 0xNN` (its operator new size, where it is allocated) and
`// 0xNN` offsets. Checks, all to be kept clean:

    python3 tools/layoutcheck.py                 # sizes and offsets
    python3 tools/sizeofcheck.py                 # operator new sizes in the binary
    python3 tools/vtcheck.py                     # vtables slot by slot (3 thunk names left)
    python3 tools/moccheck.py                    # moc tables
    python3 tools/metadump.py target/meegotouchhome > build/meta.txt
    python3 tools/mocdiff.py build/meta.txt      # signatures and parameter names

SwipeSwitcherButtonViewXEventListener (0xc bytes, view pointer at 8) has no header, it belongs
in swipeswitcherbuttonview.cpp. SwipeLauncherLayoutAnimation::AnimationItem is only declared.

### Guesses

Names of classes, signals, slots, properties, styles and models are from the binary. These are not:

- all member variable names, and all names of non-virtual functions that are not slots
  (backupservice: derived from the adaptor's methods)
- SwipePage: its three virtual functions setVisible, setPositionIndicatorVisible, resetPosition
- SwipeLauncherLayoutAnimation::setInitialDelay (vtable slot 23)
- style setters `ZoomEasingCurveOvershoot` and `EasingCurveType`: only that they differ from the
  property name is known
- enumerators in SwipeSwitcherButtonModel::State, SwipeLauncherButtonModel::EditModeState and
  VisualModeState
- default argument values, except those with a cloned moc entry
- SwipeEventFeedItemData: which of the strings is title, body, footer, action, url, sourceName and
  sourceDisplayName. Icon (0x28, 0x2c), images (0x30) and video (0x34) are confirmed.
- swipeswitcherview.h `unused4c` (no use found), swipeeventfeedareaview.h `unused10` (type
  unknown) and `networkAvailable` (0xa4, meaning guessed)

## Work packages

Three packages of about 120 KB. A header belongs to the package that owns its .cpp; headers
without one belong to:

- **A** event feed: also swipepage.h, include/compat/thumbnailer.h, swipeeventfeed*, date and
  swipeeventsview style and model headers
- **B** launcher: also all swipelauncher* and widgetscaleanimation style and model headers
- **C** switcher, desktop, notifications, status, main: also all remaining style and model headers

A change in a header of another package: small, in its own commit, `<header>: ...`. Layouts are
checked, so changes should be types and names.

Good first units: date, widgetscaleanimation, swipelauncherfolderbuttonview,
notificationarealayoutanimation. swipeeventfeedarea alone is 61 % of package A.

Paths in the table: "home" is ~/MeeGo/meegotouchhome-pr13, "system-ui" is
~/MeeGo/nemomobile-graveyard/meegotouch-systemui, "the 1.3.2 library" is
~/MeeGo/meegotouchhome-pr13/src/libmeegotouchhome. An ancestor is an older version of the same class.
An analogue is a different class with a similar job, found by name; how much code is
shared has not been checked. "matched" is the share of the unit's bytes that quickreport counts as equal.

The table is written by `python3 tools/unittable.py` (package and ancestor: tools/packages.json).

<!-- UNITS -->
| unit | start | bytes | funcs | unnamed | package | header | matched | open ancestor or analogue |
|---|---|---|---|---|---|---|---|---|
| main | 25444 | 504 | 4 | 0 | C | - | 100.0% | analogue: src/home/main.cpp in meegotouchhome-pr13 |
| notificationareasink | 2563c | 19476 | 62 | 1 | C | notificationareasink.h | 100.0% | home `git show 370b9c6:home/notifications/notificationareasink.cpp`; system-ui `git show 1b2d526:src/systemui/notifications/notificationareasink.cpp` |
| swipedesktopview | 2a250 | 20540 | 50 | 11 | C | swipedesktopview.h | no source | analogue: desktopview.cpp in the 1.3.2 library |
| swipelauncherview | 2f28c | 8808 | 27 | 7 | B | swipelauncherview.h | no source | analogue: launcherview.cpp in the 1.3.2 library |
| swipeswitcherview | 314f4 | 21656 | 60 | 22 | C | swipeswitcherview.h | no source | analogue: switcherview.cpp in the 1.3.2 library |
| swipeevents | 3698c | 796 | 20 | 1 | A | swipeevents.h | 100.0% | none known |
| swipeeventsview | 36ca8 | 5744 | 16 | 2 | A | swipeeventsview.h | no source | none known |
| date | 38318 | 3660 | 19 | 1 | A | date.h | no source | none known |
| swipeswitcherbuttonview | 39164 | 11172 | 42 | 7 | C | swipeswitcherbuttonview.h | no source | analogue: switcherbuttonview.cpp in the 1.3.2 library |
| notificationarea | 3bd08 | 4732 | 24 | 1 | C | notificationarea.h | 100.0% | home `git show 370b9c6:home/notificationarea.cpp`; system-ui `git show 5b17c3b:src/systemui/statusindicatormenu/notificationarea.cpp` |
| notificationareaview | 3cf84 | 7396 | 19 | 1 | C | notificationareaview.h | 100.0% | home `git show 370b9c6:home/notificationareaview.cpp`; system-ui `git show 1c0a3c5:src/systemui/statusindicatormenu/notificationareaview.cpp` |
| widgetnotificationsink | 3ec68 | 4064 | 10 | 1 | C | widgetnotificationsink.h | 100.0% | home `git show 370b9c6:home/notifications/widgetnotificationsink.cpp`; system-ui `git show 57d6ad9:src/systemui/notifications/widgetnotificationsink.cpp` |
| pathtransformlayoutanimation | 3fc48 | 4240 | 25 | 10 | C | pathtransformlayoutanimation.h | no source | analogue: transformlayoutanimation.cpp in the 1.3.2 library |
| eventfeeditemanimation | 40cd8 | 1132 | 7 | 2 | A | eventfeeditemanimation.h | no source | none known |
| swipeeventfeeditem | 41144 | 7312 | 38 | 20 | A | swipeeventfeeditem.h | no source | none known |
| swipeeventfeeditemview | 42dd4 | 11172 | 34 | 12 | A | swipeeventfeeditemview.h | no source | none known |
| swipeeventfeedarea | 45978 | 72552 | 87 | 44 | A | swipeeventfeedarea.h | no source | none known |
| swipeeventfeedareaview | 574e0 | 13516 | 34 | 9 | A | swipeeventfeedareaview.h | no source | none known |
| swipeeventfeeddbusadaptor | 5a9ac | 392 | 10 | 0 | A | swipeeventfeeddbusadaptor.h | no source | none known |
| swipehomeapplication | 5ab34 | 2000 | 11 | 0 | C | swipehomeapplication.h | 100.0% | analogue: homeapplication.cpp in the 1.3.2 library |
| swipeswitcher | 5b304 | 8276 | 38 | 3 | C | swipeswitcher.h | no source | analogue: switcher.cpp in the 1.3.2 library |
| swipeswitcherbutton | 5d358 | 1944 | 22 | 3 | C | swipeswitcherbutton.h | no source | analogue: switcherbutton.cpp in the 1.3.2 library |
| swipeclosebutton | 5daf0 | 456 | 10 | 0 | C | swipeclosebutton.h | 100.0% | none known |
| swipeclosebuttonview | 5dcb8 | 2284 | 15 | 1 | C | swipeclosebuttonview.h | no source | none known |
| swipelauncher | 5e5a4 | 29068 | 58 | 17 | B | swipelauncher.h | no source | analogue: launcher.cpp in the 1.3.2 library |
| swipelauncherpage | 65730 | 26992 | 68 | 29 | B | swipelauncherpage.h | no source | analogue: launcherpage.cpp in the 1.3.2 library |
| swipelauncherpageview | 6c0a0 | 19420 | 46 | 11 | B | swipelauncherpageview.h | no source | analogue: launcherpageview.cpp in the 1.3.2 library |
| swipelauncherbutton | 70c7c | 5464 | 36 | 13 | B | swipelauncherbutton.h | no source | analogue: launcherbutton.cpp in the 1.3.2 library |
| swipelauncherbuttonview | 721d4 | 9128 | 36 | 13 | B | swipelauncherbuttonview.h | no source | analogue: launcherbuttonview.cpp in the 1.3.2 library |
| swipelauncherfolderbutton | 7457c | 3200 | 23 | 4 | B | swipelauncherfolderbutton.h | no source | none known |
| swipelauncherfolderbuttonview | 751fc | 3324 | 15 | 2 | B | swipelauncherfolderbuttonview.h | no source | none known |
| simapplication | 75ef8 | 2216 | 11 | 0 | C | simapplication.h | 100.0% | none known |
| statusindicator | 767a0 | 7296 | 50 | 0 | C | statusindicator.h | 100.0% | home `git show 8797061:home/statusindicator.cpp`; system-ui `git show 995e5bd:src/systemui/statusarea/statusindicator.cpp` |
| statusindicatorlabelview | 78420 | 1972 | 13 | 1 | C | statusindicatorlabelview.h | 100.0% | home `git show 8797061:home/statusindicatorlabelview.cpp`; system-ui `git show 19f0b1b:src/systemui/statusarea/statusindicatorlabelview.cpp` |
| contextframeworkcontext | 78bd4 | 448 | 6 | 0 | C | contextframeworkcontext.h | 100.0% | home `git show 8797061:home/contextframeworkcontext.cpp`; system-ui `git show e1ecea8:src/systemui/contextframeworkcontext.cpp` |
| swipelauncherlayoutanimation | 78d94 | 3880 | 20 | 3 | B | swipelauncherlayoutanimation.h | no source | none known |
| backupservice | 79cbc | 268 | 9 | 0 | B | backupservice.h | 100.0% | none known |
| backupserviceadaptor | 79dc8 | 364 | 9 | 0 | B | backupserviceadaptor.h | 100.0% | none known |
| swipepannableviewport | 79f34 | 2524 | 22 | 10 | A | swipepannableviewport.h | no source | none known |
| itemtransformanchor | 7a910 | 444 | 5 | 0 | B | itemtransformanchor.h | 100.0% | none known |
| imageblur | 7aacc | 1496 | 2 | 0 | C | imageblur.h | 100.0% | none known |
| notificationarealayoutanimation | 7b0a4 | 1676 | 14 | 0 | C | notificationarealayoutanimation.h | 100.0% | none known |
| widgetscaleanimation | 7b730 | 1772 | 10 | 0 | B | widgetscaleanimation.h | no source | none known |
| swipelauncherfoldercontainer | 7be1c | 12652 | 38 | 8 | B | swipelauncherfoldercontainer.h | no source | none known |
| gen_* (31 units) | 7ef88 | 80344 | 1121 | 20 | done | the class headers | 100% | - |
| moc_* (71 units) | 92960 | 37052 | 362 | 2 | done | the class headers | 100% | - |

Bytes per package: A 118800, B 124784, C 123844.
TOTAL 173000 / 173000 bytes (100.0%), 1762 / 1762 functions equal
<!-- /UNITS -->

## Linking

`make app` links build/meegotouchhome and `make check-app` compares NEEDED and the dynamic
symbols. Both need every source unit. To try earlier:
`make app LDFLAGS="-Wl,--allow-shlib-undefined -Wl,--unresolved-symbols=ignore-all"`.

## meventfeedtool

`make tool` builds meventfeedtool/main.cpp and compares it with target/meventfeedtool (md5 e37fee596bb7b16b5a17afb6275ee160).
All functions and .rodata are equal except `usage()`: the original has the first
`operator<<(ostream &, const char *)` inlined, ours calls it (2 instructions fewer, same behaviour).
Tried without success: other statement splits, a `char *` parameter, static, another order in
the file, inline parameters. libmeegotouchevents has MEventFeed::removeItem(), which the SDK header
lacks, see include/compat/meventfeed.h.

## Other tools

| tool | use |
|---|---|
| funcscan.py, mkunits.py, gen_target.py | what `make rescan` runs: find and name functions, cut units, write the objects |
| flist.py START END | functions in a range, and how each got its name |
| disaddr.py | disassemble a range of the original with names |
| vt.py CLASS OFFSET | name of a virtual slot of a library class |
| fd.py, cdiff.py | fdiff with only the differing hunks; the same without registers |
| tv.py, ordfit.py | try source variants; search a better function order in the source |
| tmplnames.py | name template instances (ambiguous ones are only listed) |
| semcheck.py, newsizes.py, imports.py | calls, fields, constants / operator new sizes / symbols, target against ours |
| checkexe.py, exetext.py | compare linked executables |
| emu/ | unicorn comparison of single functions; needs a linked app, not tried here yet |

A NONMATCHING function gets `// NONMATCHING: <why>` and has to pass semcheck and later emu.
