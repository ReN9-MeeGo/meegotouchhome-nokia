# Emulated A/B test

Our build against Nokia's app in `~/MeeGo/emutest-home` (eb3aa98), PR1.3 rootfs, touch by script.
All 19 scenarios, 23 runs (folder 4 times, switcher twice): no difference in screenshots, D-Bus logs, stored
state, windows and app output. No crashes.

Our build: md5 518839bc2d87864da68415da5fdd9baa, made from 2fe74f2.

Not covered: OpenGL, animations, real hardware, the rest of the phone. See the README there.
