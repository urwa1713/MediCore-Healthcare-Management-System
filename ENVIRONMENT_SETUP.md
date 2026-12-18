# MediCore — Development Environment Setup

This guide documents the verified C++17, CMake, Ninja, WinLibs MinGW-w64 GCC, and SFML 3.1.0 development environment for the **MediCore** (Healthcare Management System) project.

---

## 1. Verified Software Versions

| Component | Package / Source | Verified Version |
| --- | --- | --- |
| **OS** | Windows 11 (64-bit, `AMD64`) | `Windows NT 10.0.26100.0` |
| **C++ / C Compiler** | `BrechtSanders.WinLibs.POSIX.UCRT` (`winget`) | `g++` / `gcc` `16.2.0` (`x86_64-ucrt-posix-seh`, r3) |
| **Build Tool** | Bundled with WinLibs | `ninja` `1.13.2` |
| **Build System** | `Kitware.CMake` (`winget`) | `cmake` `4.4.4` |
| **Version Control** | `Git.Git` (`winget`) | `git` `2.56.1.windows.2` (`2.56.1.2`) |
| **GUI Library** | CMake `FetchContent` (`https://github.com/SFML/SFML.git`) | **SFML `3.1.0`** (pinned `GIT_TAG 3.1.0`) |
| **IDE** | Antigravity IDE | — |

---

## 2. Compiler & Project Configuration

Configured in [CMakeLists.txt](CMakeLists.txt):

- **Language Standard:** C++17 (`CMAKE_CXX_STANDARD 17`, `CMAKE_CXX_STANDARD_REQUIRED ON`, `CMAKE_CXX_EXTENSIONS OFF`)
- **Generator:** Ninja (`-G Ninja`)
- **IDE IntelliSense Support:** `CMAKE_EXPORT_COMPILE_COMMANDS ON` (generates `build/compile_commands.json`)
- **Output Directory:** `build/bin/MediCore.exe`
- **SFML Linkage:** Static libraries (`BUILD_SHARED_LIBS OFF`), linking `SFML::Graphics`, `SFML::Window`, and `SFML::System`
- **Space-in-Path Build Fix:** On Windows with MinGW (`windres.exe`), paths containing spaces (such as `DSA project`) break resource compilation for FreeType (`ftver.rc`) and FLAC (`version.rc`). `CMakeLists.txt` automatically marks those DLL version resources as `HEADER_FILE_ONLY TRUE` for static MinGW builds so the project compiles cleanly regardless of folder name.

### Project Directory Layout

```text
DSA project/
├── CMakeLists.txt          # CMake configuration & pinned SFML 3.1.0 FetchContent
├── ENVIRONMENT_SETUP.md    # Setup & build documentation
├── .gitignore              # Excludes build/ and IDE/OS temporary files
├── assets/                 # Fonts, brand icon and illustrations
├── data/                   # Local records and exports, created as needed
├── docs/                   # Architecture, requirements and viva guide
├── include/                # Headers for the data structures, managers and screens
├── src/                    # MediCore app and implementations
└── tests/                  # Core and GUI checks
```

---

## 3. Installation Instructions (Windows 11)

Run the following commands in PowerShell to install the exact same toolchain via `winget`:

```powershell
winget install --id BrechtSanders.WinLibs.POSIX.UCRT -e -s winget --accept-package-agreements --accept-source-agreements
winget install --id Kitware.CMake -e -s winget --accept-package-agreements --accept-source-agreements
winget install --id Git.Git -e -s winget --accept-package-agreements --accept-source-agreements
```

> **Note on `Ninja`:** `ninja.exe` (`1.13.2`) is already included inside the `BrechtSanders.WinLibs.POSIX.UCRT` package, so no separate Ninja installation is needed.

### Refreshing `PATH` and Verifying Installation

After installation completes, **close and reopen your terminal and Antigravity IDE** so the updated Windows User and Machine `PATH` entries take effect:

- User `PATH` includes WinLibs `mingw64\bin` (`g++`, `gcc`, `ninja`)
- Machine `PATH` includes `C:\Program Files\CMake\bin` and `C:\Program Files\Git\cmd`

Verify all five tools in a fresh PowerShell window:

```powershell
g++ --version
gcc --version
cmake --version
git --version
ninja --version
```

---

## 4. Build Commands

### First-Time Configure (Requires Internet)

CMake `FetchContent` downloads SFML `3.1.0` and its dependencies into `build/_deps/`:

```powershell
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug
```

### Build the Executable

```powershell
cmake --build build --target MediCore
```

### Subsequent Reconfigures (Offline / Fast)

Once `build/_deps/` is populated, you can reconfigure offline without re-checking GitHub:

```powershell
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug -DFETCHCONTENT_UPDATES_DISCONNECTED=ON
cmake --build build --target MediCore
```

### Optional Release Build

```powershell
cmake -S . -B build-release -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build-release --target MediCore
```

---

## 5. Run Command

From the project root:

```powershell
.\build\bin\MediCore.exe
```

The finished app opens on the MediCore dashboard. On first launch, it creates local CSV storage if needed and uses the default hospital departments and connections.

### Run on another Windows PC

- Keep the CMake-copied `assets/` folder beside `MediCore.exe`.
- Although SFML is statically linked, the current WinLibs build imports `libgcc_s_seh-1.dll`, `libstdc++-6.dll` and `libwinpthread-1.dll`. On a PC without the matching MinGW `bin` folder on `PATH`, place those DLLs from the same toolchain beside the executable.
- The standard project build uses the repository's `data/` folder. A portable executable or a differently named build directory uses `data/` next to the executable. Opening from a shortcut still uses the executable's location.
- Windows' installed Georgia Bold is used for headings when present. The app falls back to bundled Lato Bold if it cannot load Georgia.

---

## 6. Replicating This Setup on a Teammate's Windows Laptop

1. **Install the toolchain** on the teammate's Windows 10/11 (64-bit) laptop using the exact `winget` commands in Section 3.
2. **Restart the terminal / Antigravity IDE** and verify `g++`, `gcc`, `cmake`, `git`, and `ninja` all resolve and report matching versions.
3. **Open a complete copy of the source.** Extract the submission ZIP, or clone a repository that contains `src/`, `include/`, `assets/`, and `tests/`. CMake generates the local `build/` directory.
4. **Configure and build** using CMake and Ninja:
   ```powershell
   cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug
   cmake --build build --target MediCore
   ```
   Because `CMakeLists.txt` pins SFML to `GIT_TAG 3.1.0`, both team members automatically build the exact same SFML `3.1.0` source with matching C++17 MinGW-w64 UCRT toolchains.
5. **Run MediCore:**
   ```powershell
   .\build\bin\MediCore.exe
   ```

---

## 7. Team Project Guidelines Reminder

- Keep all `build/` artifacts untracked (`.gitignore`).
- Implement all required data structures manually in `include/` and `src/` without using built-in STL containers inside data structure implementations.
- Keep local patient and other runtime CSV records, report exports, and recovery files out of Git.
