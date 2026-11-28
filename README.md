# Ayatana Application Indicators

### Build dependencies:

- `cmake`
- `cmake-extras`
- `intltool`
- `glib2-devel`

### Runtime dependencies:

- `glibc`
- `glib2`
- `gdk-pixbuf2`
- `dconf`
- `at-spi2-core`
- `libayatana-appindicator-glib`
- `glib2`
- `pango`
- `gtk3`
- `ayatana-ido`
- `libayatana-indicator`

### Release build:

```
cmake -S . -B build
cmake --build build
cmake --install build
```

### Test build:

```
cmake -DCMAKE_BUILD_TYPE=Debug -S . -B build
cmake --build build
```
