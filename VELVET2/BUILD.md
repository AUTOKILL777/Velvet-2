# Building VELVET-2

VELVET-2 uses CMake and fetches JUCE 8.0.15 automatically. The same CMake
project builds VST3, AU (macOS only) and the Standalone application.

## Common requirements

* CMake 3.22 or newer
* A C++17 compiler (Apple Clang, MSVC 2019+, GCC 9+, Clang 10+)
* Git (FetchContent clones JUCE)
* Internet access on the first configure (or pre-install JUCE and set
  `FETCHCONTENT_SOURCE_DIR_JUCE`)

Nothing else needs to be installed for macOS or Windows beyond the platform
SDKs.

---

## macOS (Apple Silicon and Intel)

1. Install Xcode (or the Command Line Tools) and CMake:

   ```bash
   xcode-select --install
   brew install cmake
   ```

2. Configure and build:

   ```bash
   cmake -S . -B build -G Xcode -DCMAKE_BUILD_TYPE=Release
   cmake --build build --config Release
   ```

   Or with Makefiles/Ninja:

   ```bash
   cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
   cmake --build build -j
   ```

3. Artefacts (with `COPY_PLUGIN_AFTER_BUILD` on, the plug-ins are also copied
   to the user plug-in folders):

   ```
   build/Velvet2_artefacts/Release/VST3/Velvet-2.vst3
   build/Velvet2_artefacts/Release/AU/Velvet-2.component
   build/Velvet2_artefacts/Release/Standalone/Velvet-2.app
   ```

4. Universal binary (optional):

   ```bash
   cmake -S . -B build-universal -DCMAKE_BUILD_TYPE=Release \
         -DCMAKE_OSX_ARCHITECTURES="arm64;x86_64"
   cmake --build build-universal -j
   ```

5. First launch of the AU: macOS validates plug-ins out of process. If you
   built unsigned, run `auval -v aufx Vlv2 Vlvt` to check it, or open the
   plug-in in a host that allows unsigned development builds. For distribution,
   sign the bundles with your Developer ID and notarise them as usual.

The AU component is installed to `~/Library/Audio/Plug-Ins/Components/`, VST3
to `~/Library/Audio/Plug-Ins/VST3/`.

---

## Windows 10 / 11

1. Install Visual Studio 2022 with **Desktop development with C++**, plus CMake
   (bundled with VS, or from cmake.org).
2. From a Developer PowerShell:

   ```powershell
   cmake -S . -B build -G "Visual Studio 17 2022" -A x64
   cmake --build build --config Release
   ```

3. Artefacts:

   ```
   build\Velvet2_artefacts\Release\VST3\Velvet-2.vst3
   build\Velvet2_artefacts\Release\Standalone\Velvet-2.exe
   ```

4. Default install locations: `C:\Program Files\Common Files\VST3\` for the
   plug-in. `COPY_PLUGIN_AFTER_BUILD` copies the VST3 there when the build has
   permission (otherwise copy the bundle manually).

For an installer, package the `.vst3` folder with Inno Setup, WiX or the
Windows Package Manager; no registry entries are required.

---

## Linux (VST3 + Standalone)

Install the JUCE dependencies (Ubuntu/Debian):

```bash
sudo apt install build-essential cmake git \
  libasound2-dev libx11-dev libxext-dev libxinerama-dev libxrandr-dev \
  libxcursor-dev libxcomposite-dev libfreetype-dev libfontconfig1-dev \
  libgl1-mesa-dev
```

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j$(nproc)
```

Artefacts:

```
build/Velvet2_artefacts/Release/VST3/Velvet-2.vst3
build/Velvet2_artefacts/Release/Standalone/Velvet-2
```

A prebuilt Linux build produced during development is included in
`Release/Linux-x86_64/` (VST3 bundle and Standalone). It was built without LTO;
rebuild from source for your own distribution.

---

## CMake options

| Option | Default | Meaning |
|---|---|---|
| `VELVET2_BUILD_TESTS` | ON | Builds the standalone DSP engine suite |
| `VELVET2_BUILD_PLUGIN_TESTS` | OFF | Builds the headless AudioProcessor test app (compiles the plug-in sources again, so it is opt-in) |
| `VELVET2_COPY_PLUGINS` | ON | Copy built plug-ins into the system plug-in folders |
| `VELVET2_ENABLE_LTO` | ON | Link-time optimisation for release builds (slower link) |
| `FETCHCONTENT_SOURCE_DIR_JUCE` | – | Use a local JUCE checkout instead of downloading |

Example:

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release \
      -DVELVET2_ENABLE_LTO=OFF \
      -DVELVET2_COPY_PLUGINS=OFF
```

---

## Tests

Engine suite (no JUCE required):

```bash
cmake -S Tests -B build-tests -DCMAKE_BUILD_TYPE=Release
cmake --build build-tests -j
./build-tests/velvet2_tests
```

Plug-in suite (opt-in, since it compiles the plug-in sources a second time):

```bash
cmake --build build --target Velvet2PluginTests
./build/Velvet2PluginTests_artefacts/Release/Velvet2PluginTests
```

Or through CTest:

```bash
cd build && ctest --output-on-failure
```

---

## Validation checklist

* `auval -v aufx Vlv2 Vlvt` (macOS) — AU validation
* Host scan: the VST3 reports `Velvet-2` with manufacturer `Velvet Audio Labs`
* Automation: move Peak Reduction, Gain, Mix, Color, Stereo Link and record the
  movements; the IDs are stable and will not change in future versions
* State: save the session, reopen, confirm every control and the A/B slot
  restore
* Latency: 2× oversampling reports a small latency; 8× reports more; the host
  compensation keeps parallel compression aligned
