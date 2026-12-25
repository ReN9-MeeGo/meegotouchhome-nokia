# Package A: event feed

Nine units, 267 functions. All match except seven in swipeeventfeedarea (quickreport).

| unit | bytes | functions | matched |
|---|---|---|---|
| date | 3660 | 19/19 | 100 % |
| swipeeventsview | 5744 | 16/16 | 100 % |
| eventfeeditemanimation | 1084 | 5/5 | 100 % |
| swipeeventfeeditem | 7360 | 40/40 | 100 % |
| swipeeventfeeditemview | 11168 | 34/34 | 100 % |
| swipeeventfeedarea | 72548 | 80/87 | 63.4 % |
| swipeeventfeedareaview | 13516 | 34/34 | 100 % |
| swipeeventfeeddbusadaptor | 392 | 10/10 | 100 % |
| swipepannableviewport | 2524 | 22/22 | 100 % |

## NONMATCHING, all in swipeeventfeedarea

Strings, call targets, compare immediates and struct offsets were counted on both sides and agree,
except where noted.

| address | function | difference |
|---|---|---|
| 4a434 | refreshVisibleItems | 227 instructions, not 225: &removed is kept in a register and spilled. With the two lists declared the other way round it is 225, but their stack slots are swapped |
| 4a894 | itemCount | `cmp a, b` is `cmp b, a` in the foreach loop, so the other of two equal values is stored |
| 4b0cc | loadItems | two compares: `cmp r1, r6; bge` is `cmp r6, r1; ble` (and blt/bgt) |
| 4dd28 | updateItem | operand order of the compare in the inlined QMap::findNode, one instruction less |
| 54c60 | QMap<QString, QVariant>::findNode | operand order of one compare |
| 4edb4 | normalizeParameters | another of the insert() calls gets node_create inlined. Same text matched in 05c0755 |
| 50f84 | addItem | order of cold blocks and landing pads. The original has 7 instructions more: `count > 249` and `sharable` are tested again on two cold paths |

updateItem and findNode match with `<QtDBus>` and `<QDesktopServices>` added to the separate QSql
headers. One of the two constructor copies then differs, so this is not used.

## Settled

- SwipeEventFeedItemData text fields, from createItem (49a40): title 0xc, body 0x10, footer 0x14,
  action 0x18, url 0x1c, sourceName 0x20, sourceDisplayName 0x24. The pairs are (path, thumbnail).
- SwipeEventFeedAreaView has no member at 0xa4, the size 0xa8 is alignment. `unused10` is set to
  NULL in the constructor and never used, its type is unknown.
- Nothing in these units emits benchmarkEvent(QString), so BENCHMARKS_ON stays open.

## Guesses

- Names of members, constants, locals and of all functions that are neither virtual nor slots.
  execSQL is certain (Q_FUNC_INFO string).
- The include lists. They change the operand order of compares, see below.
- insertItemId and updateHeaderVisibility in the area view.

## Odd things in the original, kept

- SwipeEventFeedAreaView: the auto update timer emits the button's clicked(), it does not call click().
- NotificationAreaLayoutAnimation is created and not stored.

## Gotchas

- The operand order of compares, and what gets inlined, depend on the whole file: a new
  declaration or header can flip findNode, QList::append and QMap::erase.
- The declaration order of two ints decides their stack slots (insertItemId), a named QRectF
  instead of a temporary moves all later slots (updateItemVisibility).
- pairnames swaps functions of the same size: check such pairs by hand.
