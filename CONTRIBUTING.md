# Contributing

Please open an issue before you start on a larger change. One topic per issue and per pull request.

## Build and test

```bash
cmake -S . -B build -G Ninja -DCMAKE_INSTALL_PREFIX=/usr -DBUILD_TESTING=ON
cmake --build build
ctest --test-dir build
```

It needs CMake, Ninja, pkg-config, a C++17 compiler, Qt 6.6 or newer (Declarative, with its private headers), wayland-client, wayland-scanner, wayland-protocols and
libudev. The tests also need `dbus-run-session`. `install.sh` has the package names for each distribution. At run time it needs Quickshell 0.3 or newer. The installer builds that
if there is none, which needs more packages, such as Qt Wayland, Qt Shader Tools, jemalloc and CLI11. They are in the same lists.

For packagers: the private headers mean a rebuild for each Qt version. `DESTDIR`, `CMAKE_INSTALL_LIBDIR` and `CMAKE_INSTALL_LIBEXECDIR` work, but the service and the desktop files
expect the prefix `/usr`. The build uses no network.

## Another compositor

"When covered" needs one answer from the compositor: does a window cover this rectangle on this output? Stay for Music and Battery needs a second: is a window fullscreen on it? driftwm gives both. Another compositor can, if it reports where its windows are and says when that changes.

1. Add `backend/<Name>CoverSource.{h,cpp}` with a subclass of `CoverSource` from `backend/CoverWatch.h`. `DriftwmCoverSource` is the example.
   - `covered(output, area)` answers for a rectangle in the output's logical pixels. It returns `std::nullopt` for an output the compositor hasn't reported yet. A fullscreen window covers every rectangle on its output.
   - `fullscreen(output)` tells whether a window is fullscreen on the output. It returns `false` for an output the compositor doesn't report.
   - Emit `changed()` whenever an answer may differ. The delays before hiding and showing are added to `covered` for every compositor; `fullscreen` counts at once.
   - `start()` runs once at startup and holds it up, so it returns `nullptr` quickly when the compositor isn't there. driftwm's waits 150 ms at most.
   - Read the socket's path from an environment variable, as `DRIFTWM_SOCKET` does, so tests never talk to the session they run in.
2. Add one line for it to `startSource()` in `backend/CoverWatch.cpp`.
3. Add the two files to `COVER_SOURCES` in `CMakeLists.txt`.
4. Add the compositor's name under "When the island hides" in `docs/settings.md` and next to driftwm in the help of Stay for Music and Battery in `settings-app/BehaviorPage.qml`.
5. Add tests next to driftwm's in `tests/cover_watch_tests.cpp`. Then run flotsam in that compositor and move a window over the island.
