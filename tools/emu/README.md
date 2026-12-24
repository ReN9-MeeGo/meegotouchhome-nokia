# Emulator comparison of non-matching functions

Runs the target function and ours in unicorn on the same random memory with all calls stubbed, and
compares calls, arguments, memory writes and return values. It found acceptCall and
doCheckReleasableWaitingCalls in call-ui and isValidNumber in call-history, which reading had missed.

Works for PIC executables (call-ui, call-history), non-PIC ones (celluid, linked at 0x8000) and shared
libraries, prelinked or not.

## Input files

`mkinput.sh REPO TARGET OURS OUTDIR` collects them after a full build. They are Nokia code or build
output, so OUTDIR must stay out of git.

| file | what | made by |
|---|---|---|
| `target.elf` | Nokia's binary | copied from the repo's `target/` |
| `ours.elf` | our linked binary with symbols (not stripped) | `make app`, `make exe` or `make lib` |
| `funcinfo.json` | address, name and size of each target function | `tools/funcinfo.json` of the repo |
| `strong.txt` | names of the global functions, which are stubbed | `nm build/base/*.o`, type `T` |

Everything else is not stubbed and runs for real: weak symbols (templates, inline functions) and
static functions.

    python3 -m venv v && v/bin/pip install unicorn pyelftools numpy capstone
    ./mkinput.sh ~/MeeGo/celluid-match target/celluid build/celluid /tmp/in/celluid
    EMU_DIR=/tmp/in/celluid python3 fuzz.py -s20 -w8 PinCodeQueryUI::closeUi

`EMU_DIR` defaults to `emu/` beside the scripts. c++filt must be installed.

## Scripts

- `fuzz.py [options] NAME...` many random runs guided by coverage. NAME is a part of the demangled
  name, `^NAME` its start, `A=B` pairs a target and an own function with different names and
  `@ADDR=@ADDR` does so by address (compiler clones such as `T.3390`).
  - constructors and destructors have several variants with one demangled name. The first variant that
    both sides have is used; give the mangled name (`_ZN16PinCodeSessionIfD0Ev`) for another one
  - `-sSECONDS` per worker (20), `-wWORKERS` per function (4), `-jPROCESSES` (11)
  - `-tNAME` do not stub NAME, needed when one side has it inline and the other calls it
  - `-oNAME=WORDS` size of the object that functions with NAME return through a hidden pointer. The
    default is one word. `ind@` means virtual calls, `-oind@=4` returns a QModelIndex
  - environment: `MAXEV` events (150) and `MAXB` blocks (1500) before a run is stopped
- `one.py NAME INDEX [-eEVENTS] [-b]` replays a failing run of the last fuzz.py, `-b` prints the blocks
- `tr.py NAME INDEX ADDR` shows who writes ADDR in such a run
- `listing.py t|o NAME|ADDR [BYTES]` disassembly of target or ours with names and literals
- `conn.py FILE` a few plain runs of constructors, FILE has one name prefix per line
- `kinds.py NAME` counts the first differences of the kept failing runs, to see what kind they are
- `cmp.py`, `emu.py` shared code

## Reading the report

- `DIFF` a call, argument or write differs. `RET` only the return value, which is noise for a void
  function. `END` one side returned and the other crashed.
- Suffix `u`: unaligned or tiny pointers were used. Such a difference may be real (isValidNumber
  showed up only here), so look at it. In a non-PIC executable small numbers are also valid image
  addresses, and an unaligned read can return a part of the address of a copied object or a vtable.
  The images differ, so most of these are noise there. `kinds.py` shows it at a glance.
- Suffix `0`: a wild pointer read the ELF headers or the code, or ran code outside .text. Noise.
- A list or map with elements inside the image gives a DIFF that is noise too: `D0` or `F:?` in the
  arguments just before it.
- `last argument differs`: the called function is probably static and has one argument less.
- `extra argument differs`: the register after the declared arguments. Real only when the function
  returns an object through a hidden pointer, else a leftover value.
- `cov A/B`: blocks of the target reached, of those not only reachable from exception handling.
  "No difference" says nothing about the uncovered ones, read them.
- `data ... CONTENTS DIFFER`: static data that both sides use at the same place is not the same.
- Asserts print the path of our sysroot, the common part of the path is compared.

## Limits

Landing pads (exceptions) never run. Results are random, so rare paths need a longer run (`-s`, `-w`). Contents behind a pointer passed to a call are compared for
const references only, one word (eight for QRectF). A float argument passed in memory is not compared.
Objects copied from libraries into the executable start as 1, 0, 0... on both sides.
