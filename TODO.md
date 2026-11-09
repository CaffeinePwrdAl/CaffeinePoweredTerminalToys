# Matrix Rain – TODO

## Current State

- C++ Matrix-style falling text effect using Windows Console API behind `ITerminal` abstraction.
- `WindowsTerminal` implementation emits ANSI true-colour escapes (`\x1b[38;2;R;G;B m`) and background colour escapes (`\x1b[48;2;R;G;B m`).
- `MatrixEffect` manages per-column streams with pre-filled trails, colour cycling on wrap, "run out" fade-out, and a cinematic typed intro with knock pulses.
- `--perf` flag runs 10 s, times `pollKey` / `updateStreams` / `render` separately, and appends a timestamped entry to `perf_log.txt`.
- Build: `cmake --build build -j9` → `build\Debug\matrix_rain.exe`.

## Performance Problem (from perf_log.txt)

| Resolution | FPS  | Render (ms) | Update (ms) |
|------------|------|-------------|-------------|
| 120×30     | 33–35| 27–28       | 1.3–1.6     |
| 120×30     | 21–25| 38–45       | 1.8–2.3     |

**Root cause:** `render()` iterates column-by-column, calling `moveCursor(row, col)` + `writeCharRaw(ch)` for every active cell (~1,800 cursor moves + ~1,800 `WriteConsoleA` calls per frame). This is the dominant cost.

## Next Steps

### 1. Rewrite `render()` to iterate row-by-row (primary fix)

- Position the cursor **once per row** (`moveCursor(row, 0)`), giving only ~30 cursor moves total.
- Walk each row left-to-right, accumulating characters into a `std::string` buffer.
- Only call `setColour` when the colour actually changes between consecutive cells.
- Flush the accumulated buffer with a single `writeString(buf, colour)` per colour segment.
- Expected result: render drops from ~27–45 ms to well under 16 ms (target ≥ 60 fps).

**File to edit:** `src/matrix_effect.cpp` – replace the existing `render()` body.

### 2. Re-run `--perf` and verify FPS improvement

- Build, run `matrix_rain.exe --perf`, check new `perf_log.txt` entry.
- Confirm render is now < 16 ms average and FPS is ≥ 55.

### 3. (Optional) Further micro-optimisations if still below target

- Batch consecutive same-colour cells into a single `writeString` call (already covered by step 1).
- Avoid per-cell `std::fmod` / division in the shade interpolation; pre-compute per-stream colour LUTs at init.
- Consider writing the entire row as one `writeString` if the palette is reduced to ≤ 2 colours per row.

## Files That Will Need Editing

| File | Why |
|------|-----|
| `src/matrix_effect.cpp` | Rewrite `render()` to row-by-row batched output |

No other files are expected to change for this performance fix.
