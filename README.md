# The Invincible Southern Soaring Eagle

A desktop Xiangqi (Chinese chess) application built with C++17 and Qt Widgets. Explore positions and game records, customize the board, and analyze positions with external UCI engines.

![Main window](resources/UI.png)

## Features

- Interactive Xiangqi board, move navigation, position editing, and player clocks.
- Custom board, piece sets, and background settings.
- Engine management and UCI analysis with configurable engine options.
- Dockable views for engine analysis, secondary engine analysis, books, and the move list.
- Move notation options for Chinese, English/WXF, and coordinate/ICCS display.
- Game record and library import, with export for selected formats.

### Position

Use the position editor to set up custom Xiangqi positions by placing or removing pieces, resetting to the initial or kings-only layout, and choosing the side to move.

![Position editor](resources/UI_2.png)

### Engine analysis

The engine docks display search information and principal variations from compatible external engines. Available fields depend on the engine and its UCI output.

![Engine analysis](resources/UI_5.png)

### Engine settings

Configure thinking limits, manage external UCI engines, tune engine parameters, and review multi-engine options in one dialog.

| Think configuration |
|---|
| ![Think configuration](resources/UI_3.png) |

| Manage engines |
|---|
| ![Manage engines](resources/UI_4.png) |

## File formats

The file I/O code provides readers for PGN, XQF, CHE, MXQ, PFC, CBR, and CBL. Export support is implemented for PGN, XQF, MXQ, PFC, and CBR. CBL is a game library format.

Support can vary with the file variant and its contents.

## Build

### Requirements

- CMake 3.16 or newer
- A C++17 compiler
- Qt 5 or Qt 6 with Widgets, Multimedia, and LinguistTools

### Windows

1. Install Qt with the Widgets, Multimedia, and LinguistTools components and a matching compiler kit.
2. Open `CMakeLists.txt` in Qt Creator.
3. Select the matching kit, configure the project, then build and run the `chess` target.

### Linux (Ubuntu / Debian)

Install the compiler, CMake, and Qt 6 development packages:

```sh
sudo apt update
sudo apt install build-essential cmake qt6-base-dev qt6-multimedia-dev qt6-tools-dev qt6-tools-dev-tools
```

From the repository root:

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
./build/chess
```

Package names may differ on other Linux distributions.

### macOS (Homebrew)

Install CMake and Qt 6 with Homebrew. Install the Xcode Command Line Tools if a compiler is not already available.

```sh
xcode-select --install
brew install cmake qt
```

From the repository root:

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH="$(brew --prefix qt)"
cmake --build build --parallel
open build/chess.app
```

The macOS target is configured as an application bundle. Its location can vary with the CMake generator.

### Command line

From the repository root, with Qt available to CMake:

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --parallel
```

If CMake cannot find Qt, set `CMAKE_PREFIX_PATH` to the Qt installation directory for your compiler kit. The executable location depends on the platform and generator. The build copies the `img`, `sound`, and `resources` directories beside the executable.

## Project layout

| Directory | Contents |
|---|---|
| `src/board` | Board rendering, move logic, and game file I/O |
| `src/xiangqi` | Xiangqi board widget, pieces, and move generation |
| `src/engine` | UCI analysis session and output handling |
| `src/docks` | Dock views for engines, books, and move lists |
| `src/dialogs` and `src/menus` | Settings dialogs and application menus |
| `src/ui` and `src/widgets` | Main window and reusable widgets |
| `translations` | Qt translation sources |

## Continuous integration

GitHub Actions includes a build workflow for Windows and Linux and a release workflow triggered by version tags beginning with `v`.

## Development

Open an issue for bugs or feature proposals. When contributing, describe the change and how it was checked. Development plans and walkthroughs are kept in the repository alongside the source.

## License

Licensed under the GNU General Public License v3.0. See [Copying.txt](Copying.txt).

## Author & Contact

Developed by Minh. Project discussions and issues are welcome on [GitHub](https://github.com/minh-9999/the-invincible-southern-soaring-eagle/issues). For questions, suggestions, or collaboration opportunities, feel free to reach out:

- **Author:** Minh
- **Email:** ngo.chu.le.vuong@gmail.com
- **WeChat ID:** ChienThan88

![WeChat QR](https://i.ibb.co/qYhSfyHy/my-qr.jpg)
