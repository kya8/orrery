## 01 · Hints

1. The path starting with `:/` asks Qt's in-process resource system. Copying
   the text file next to the executable won't register it.
2. Put `qt_add_resources` after the target exists. Its first argument is the
   target. The second is the resource set name, which does not appear in the
   path.
3. Match the names exactly. `PREFIX "/station"` plus `FILES call-sign.txt`
   produces the path that `main.cpp` opens. Look for the generated
   `qrc_station_data.cpp` below `build/workshops/qml/dev/lessons/01-kit/`.
