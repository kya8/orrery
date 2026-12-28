# Builds and tools

[Course map](../README.md) · [Qt for a C++ programmer](qt-for-cpp.md)

All commands below start at the workspace root. The `orrery` and `orrery.ps1`
scripts build and start the same C++23 launcher, `build/tui/bin/orrery`
(`orrery.exe` on Windows). Its separate CMake preset keeps the launcher
available even if a CMake edit breaks an exercise. The build, check and
lint targets are also available directly through CMake and CTest.

## Select a kit

CMake reads the `Qt6_ROOT` environment variable when it looks for Qt.
For a local installation, set it to the desktop kit directory containing
`bin`, `lib` and `qml`. Skip the export if CMake already finds your kit.
The launcher, all three presets and both standalone demos use the same
setting.

On Windows, use a Visual Studio Developer PowerShell in Windows Terminal.
Choose a compiler target that matches the Qt kit, such as x64 for an
x64 MSVC kit. Use `.\orrery.ps1 qml` for the guide's `./orrery qml` commands.

```powershell
$env:Qt6_ROOT = 'C:\path\to\your\qt-kit'
.\orrery.ps1 qml 04
```

The PowerShell launcher adds the selected Qt binary directory to `PATH`
for the session it launches. For direct runs of a built executable, use
`$env:PATH = "$env:Qt6_ROOT\bin;$env:PATH"` in that shell.

On macOS and Linux, select a kit with `export Qt6_ROOT="/path/to/your/qt-kit"`.
The CMake commands below work on all three platforms.

```sh
cmake --list-presets
cmake --preset dev
cmake --build --preset dev
```

Configuring `dev` copies missing exercise files into
`local/workshops/qml/exercises/`. Edit those copies in your editor or IDE.
Reconfiguring preserves them.
The build uses those files and includes the demos, preview, Qt Quick
Test host and interop plugins. A build can succeed with unfinished
lessons. A check asks whether the behavior is right.

Confirm the reported Qt version and path in the configure output.
CMake caches the kit for each build directory. To switch kits, export
the new `Qt6_ROOT` and refresh the presets you use. Your edits live
outside the build tree.

```sh
cmake --fresh --preset tui
cmake --fresh --preset dev
cmake --fresh --preset solutions
```

The imported targets select headers, definitions and libraries from that
installation. Use its matching tools to inspect the output. The project
uses C++23 with compiler extensions disabled.

## Run a single exercise by hand

```sh
cmake --build --preset dev --target prepare_11
ctest --preset dev -R '^11-'
cmake --build --preset dev --target lint_11
cmake --build --preset dev --target run_11
```

Replace 11 with a two-digit lesson number. `prepare_NN` builds prerequisites,
`run_NN` launches the example, and `lint_NN` covers the view files from 03
on. The CTest filter matches the lesson number at the start of each name.
Lesson 03 has separate lint and launch checks. Only the workshop launcher
records progress.

**Reference builds** use a second preset.
[Lessons.cmake](../../../runners/qt/Lessons.cmake) stages the tracked
answers and support code in `build/workshops/qml/solutions/answers/`,
independently of your local edits. Run the following for a complete working
build even while your own solutions are in progress.

```sh
cmake --preset solutions
cmake --build --preset solutions
ctest --preset solutions
cmake --build --preset solutions --target run_15
```

## Inspect what Qt generates

Choose a build step and locate the symbol in the generated file. The exact
intermediate paths can vary by Qt version.

- `moc` — Build `lesson_02` and search below
  `build/workshops/qml/dev/lessons/02-events` for `moc_beacon.cpp`. Find
  the implementation of `Beacon::pulse`.
- `rcc` — Build the solution to 01. Find `qrc_station_data.cpp` below
  `build/workshops/qml/solutions/lessons/01-kit` and trace how the resource
  is registered.
- **QML compilation** — In
  `build/workshops/qml/dev/lessons/03-tools/.rcc/qmlcache/` inspect
  `lesson_03_Main_qml.cpp`. Qt can compile eligible bindings to C++ and keep
  bytecode for others.
- **Type registration** — Find `lesson_11_qmltyperegistrations.cpp` in
  `build/workshops/qml/dev/lessons/11-properties`. Look for the module URI.
- **Tooling metadata** — Open
  `build/workshops/qml/dev/qml/Lab/Properties/lesson_11.qmltypes`.
  Find `seconds` and compare its reader, writer and notification with
  [exposure.hpp](../exercises/11-properties/exposure.hpp).

`qt_add_qml_module` ties these steps together. Lesson 03 and the demos attach
a module directly to an executable. In 11–15, each C++ implementation is
a shared library plus a loadable plugin. For example, `import Lab.Properties`
resolves to `Lab/Properties/qmldir` beneath an import root. The preview passes
`build/workshops/qml/dev/qml` as that root and reads `Main.qml` from the
exercise folder. The module can therefore be reused by the preview and
the check host.

## Edit and diagnose

- **Qt Creator** — Open the root `CMakeLists.txt` with the desktop kit and
  `dev` preset. Select `observatory` or `bindings` for a complete app.
  For an exercise use `./orrery qml run NN` or the CMake target `run_NN`. The
  `preview` binary itself expects a file and an import path.
- **Other editors** — Point clangd at
  `build/workshops/qml/dev/compile_commands.json`.
  After building, configure your editor's QML language server with the
  executable at `$Qt6_ROOT/bin/qmlls` and arguments
  `-b <absolute path to build/workshops/qml/dev>` and
  `-I <absolute path to build/workshops/qml/dev/qml>`.
  The first argument provides build information and the second resolves
  the custom modules.
- **Debugger** — Break at `Exposure::set_seconds`. Start
  `build/workshops/qml/dev/bin/preview` with arguments
  `local/workshops/qml/exercises/11-properties/Main.qml` and the absolute path
  of `build/workshops/qml/dev/qml`. Press **+ 5 s** and step until
  the function returns. A QML write arrives in the C++ setter.
- **Formatting** — The following command prints a reformatted document to
  stdout. You can compare it with your copy before choosing an in-place edit.

```sh
"$Qt6_ROOT/bin/qmlformat" local/workshops/qml/exercises/05-bindings/Main.qml
```

### Follow a failing check

Open [the shutter check](../exercises/07-signals/tst_lesson.qml). A
`TestCase` waits until the window is shown. One function clicks the control
and a `SignalSpy` records how often the signal fired and which arguments
arrived. Another function sends a signal directly to isolate the receiver.
Read the failure message and the actual and expected values. The reported
line points to the check. Use it to find the relevant TODO in the component.

For detailed output from an individual test function, run

```sh
cmake --build --preset dev --target prepare_07
QT_QPA_PLATFORM=offscreen QT_QUICK_BACKEND=software \
  build/workshops/qml/dev/bin/quick_checks \
  -import "$PWD/build/workshops/qml/dev/qml" \
  -input local/workshops/qml/exercises/07-signals/tst_lesson.qml \
  Burst::test_payload -v2
```

The [test host](../../../runners/qt/quick_checks.cpp) uses Qt Quick Test's
main macro. Building it here allows macOS to load your locally compiled
plugins. The checks run offscreen. `./orrery qml run` uses a desktop window.

### Common diagnostics

- **CMake can't find Qt6** — Check the kit prefix and refresh the preset.
  Confirm that Quick Controls, the QML tools and Quick Test are installed for
  that kit.
- `module … is not installed` — Build the numbered `prepare_NN` target. Use
  `QML_IMPORT_TRACE=1 ./orrery qml run 11` to trace paths and resolved files.
- **C++ changes have no effect** — Close the preview and rerun it. A loaded
  plugin remains in the process.
- **A required property is missing** — Look at the component's caller. If it's
  a delegate, compare the required names and types with model roles.
- **A binding goes stale** — Run the following command and press **Freeze B**.
  Look for an assignment that replaced the expression.

  ```sh
  QT_LOGGING_RULES="qt.qml.binding.removal.info=true" \
    ./orrery qml demo bindings
  ```

- **A window still shows the old view** — Check the launching terminal. A
  failed live reload keeps the last good scene. Correct the syntax and save
  again.
- **A preview won't render with the usual graphics backend** — Try
  `QT_QUICK_BACKEND=software ./orrery qml run 04` for that process.
- **A CMake edit prevents other targets building** — Fix the first configure
  error. `./orrery qml diff 01` works even when configuration is broken.

## Optional API lookup without a network

If you installed the HTML manuals, find their directory with
`"$Qt6_ROOT/bin/qtpaths" --query QT_INSTALL_DOCS`. Open the following
relative files in a browser or use Qt Creator's Help mode to search a
class or QML type.

- Build commands — `qtcore/qt-add-resources.html` and
  `qtqml/qt-add-qml-module.html`
- Lifetimes and signals — `qtcore/objecttrees.html` and
  `qtcore/signalsandslots.html`
- QML syntax — `qtqml/qtqml-syntax-objectattributes.html` and
  `qtqml/qtqml-syntax-propertybinding.html`
- Views and models — `qtquick/qml-qtquick-listview.html` and
  `qtcore/qabstractlistmodel.html`
- Interop — `qtqml/qtqml-cppintegration-overview.html`
- Checks — `qtqmltest/qtquicktest-index.html`
