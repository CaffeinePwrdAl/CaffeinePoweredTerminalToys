# CaffeinePoweredTerminalToys

Terminal visual effects/toys, rendered with wide characters and true-colour ANSI escape sequences.

A test project written using Qwen 3.8 and Qwen 4 as local models with llama.cpp and vscode.

![Preview](images/preview.png)

## Building

Requires CMake (≥ 3.16) and Visual Studio / MSVC (C++20).

```powershell
cmake -S . -B build
cmake --build build --config Debug
```

Executables are produced in `build\Debug\`:

- `matrix_rain.exe`
- `letitsnow.exe`

## Applications

### `matrix_rain` (Qwen 3.8)

A cascading green "matrix rain" effect. Produced using Qwen 3.8 exporing llama.cpp with vscode and aider integration.

With this project, the end result was nice, and had the model performance testing its work along the way. Couple of bugs around terminal output near the bottom corner of the screen, added a safe row in the end as it wasn't quite able to determine what it was doing wrong. General experience was ok, though the model 'doubted itself' a lot, which was evident in the reasoning text being output. With this setup I was seeing around 40-45 tokens/s.

Delt find with the coding side of things otherwisee.

```
matrix_rain [--perf] [--sisters] [--skip-intro] [--slow] [--safe]
```

| Option         | Description                                        |
| -------------- | -------------------------------------------------- |
| `--perf`       | Run in performance mode instead of the normal loop |
| `--sisters`    | Enable "sisters" mode                              |
| `--skip-intro` | Skip the intro sequence                            |
| `--slow`       | Slow-motion mode                                   |
| `--safe`       | Safe mode (reduced intensity)                      |

### `letitsnow` (Qwen 4)

A snow storm simulation: flakes blow back and forth in eddying wind, land, and build a textured snow drift at the bottom of the screen.

This was a second experiment using Qwen 4, this model seems to be a big improvement, I have not really seen any of the issues where the model was talking to itself a lot, it ran quicker (80 tokens/s), was pretty direct with it's work.

It performed a refactor to re-use the terminal code from the matrix code app, then wrote the application based on my brief in about 4-5 minutes. A few small tweaks in terms of tweaking the constants for the accumulation rate I was after, and done.

Very impressed to be honest, a very solid improvement in both speed and quality.

```
letitsnow [--density light|medium|heavy] [--help]
```

| Option                  | Description                                              |
| ----------------------- | -------------------------------------------------------- |
| `--density light`       | Half the default flake count                             |
| `--density medium`      | Default flake count (default)                            |
| `--density heavy`       | Double the default flake count                           |
| `--help`                | Show usage and exit                                      |

Press **ESC** to quit either application.

## Project layout

```
shared/            Terminal abstraction (Windows Console, VT sequences)
matrix_cli/        matrix_rain source
letitsnow/         letitsnow source
images/            Project images
```
