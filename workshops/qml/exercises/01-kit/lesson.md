# 01 · Pack a resource with CMake

Run `./orrery qml run 01`. Qt prints its version and installation path, then
the station fails to identify itself. The text file exists on disk. Why can't
the executable read it?

## Find the kit

A Qt desktop kit pairs libraries and headers for a platform with host tools.
Look at the root `CMakeLists.txt` and `runners/qt/Lessons.cmake`. After
choosing a kit, the important steps are

```cmake
find_package(Qt6 6.8 REQUIRED COMPONENTS Core)
qt_standard_project_setup(REQUIRES 6.8)
qt_add_executable(receiver main.cpp)
target_link_libraries(receiver PRIVATE Qt6::Core)
```

The workshop asks for additional modules, which bring in Core too.
`Qt6::Core` carries include paths, compile definitions and the link dependency.
`qt_standard_project_setup` enables automatic processing of Qt metadata for
targets created afterward. `QCoreApplication` is the process-wide application
object for a console program. Here we can do the work synchronously.

## Your edit

Read `main.cpp`, then edit
**local/workshops/qml/exercises/01-kit/CMakeLists.txt**. Use
`qt_add_resources` to embed `call-sign.txt` in `lesson_01`. Give the set a
unique name such as `station_data` and use the prefix `/station`. Here's the
same pattern with a different file and target.

```cmake
qt_add_resources(receiver radio_assets
    PREFIX "/radio"
    FILES channels.txt
)
```

The Qt resource compiler (`rcc`) packs bytes into the build. With this example
`QFile` reads `:/radio/channels.txt`. A property taking a URL would use
`qrc:/radio/channels.txt`. The prefix and relative file name form the resource
path independently of the process's working directory.

## Try the build by hand

```sh
cmake --preset dev
cmake --build --preset dev --target lesson_01 --verbose
(cd / && "$OLDPWD/build/workshops/qml/dev/bin/lesson_01")
```

Run these from the workspace root. On the first build after your edit, look for
`rcc`. The last command changes directory in a subshell. If you see `KEPLER 07`
there, the resource travelled with the executable. Run `./orrery qml check 01`
to record the pass, or just save if watch mode is active.
