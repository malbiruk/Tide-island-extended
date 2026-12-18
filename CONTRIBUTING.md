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

"When covered" asks one question: does a window cover this rectangle on this output? Only driftwm answers it so far. To add a compositor:

1. Write a pair of files like `backend/DriftwmCoverSource.{h,cpp}` with a subclass of `CoverSource` (see `backend/CoverWatch.h`).
   - `covered(output, area)` gets the rectangle in the output's logical pixels. It returns `std::nullopt` while the compositor doesn't know that output yet.
   - `changed()` is emitted when the answer may have changed. The delays before hiding and showing are added for every compositor.
   - The start function runs while the island is made. It has to give up fast and return `nullptr` when the compositor doesn't answer. driftwm's waits 150 ms at most.
   - Let an environment variable point it at another socket, as `DRIFTWM_SOCKET` does, so that tests never talk to the compositor you work in.
2. Add the line that picks it to `startSource()` in `backend/CoverWatch.cpp`.
3. List the pair in `CMakeLists.txt` in both places where the driftwm pair is: the `IslandBackend` module and `cover_watch_tests`.
4. Name your compositor where driftwm is named: in docs/settings.md under "When the island hides", and in `settings-app/BehaviorPage.qml`.
