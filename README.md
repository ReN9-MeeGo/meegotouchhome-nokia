# meegotouchhome-nokia - matching reconstruction of the Harmattan home app

/usr/bin/meegotouchhome from meegotouchhome-nokia 1.3.3-1+0m8 (N9, PR1.3), Nokia's closed home
screen: launcher, switcher, events feed. Goal: C++ source that the original toolchain (Madde
gcc 4.4.1) compiles to the same code and that links into a functionally identical executable.

Status: all generated code (moc, mgen) matches, most source units are still to be written. See
the table in notes/target.md. meventfeedtool, a small tool of the same package, is in
meventfeedtool/.

Copy the originals into target/ (see target/README.md). Needs ~/MeeGo/meegotouchhome-pr13 (library
headers), ~/MeeGo/pr13-baselibs, ~/MeeGo/home-targets and the Madde SDK.

    make target                  # split the original into per-TU objects (build/target/)
    make -j3                     # build our units (build/base/)
    python3 tools/quickreport.py -v <unit>
    python3 tools/fdiff.py <unit> <name>

Match first; a function that does not match after a reasonable effort keeps an equivalent
version marked `// NONMATCHING: <why>`.

## License

Our work here is
under the GNU LGPL 2.1, like the open MeeGo Touch projects. See `LICENSE.LGPL`.
Files with their own license notice keep it. This gives no rights to
Nokia's original closed programs.
