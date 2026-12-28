# L-System Studio

A command-driven graphics program in C that grows fractals from L-systems, draws them with turtle graphics, writes text with bitmap fonts and supports full undo/redo. It uses only the C standard library.

| Plant | Koch snowflake | Dragon curve | Hilbert curve |
|---|---|---|---|
| ![Plant](docs/plant.png) | ![Koch snowflake](docs/snowflake.png) | ![Dragon curve](docs/dragon.png) | ![Hilbert curve](docs/hilbert.png) |

All four images were drawn by [`examples/gallery.txt`](examples/gallery.txt).

## Quick start

Requires GCC or Clang and GNU Make.

```sh
make
./lsystem-studio examples/gallery.txt
```

The program reads commands from the given script, or from standard input if there is none. Images are saved as PPM files.

## Example

```
NEW 600 600 16 24 48
LSYSTEM examples/snowflake.lsys
TURTLE 57 440 6 0 60 4 150 205 255
FONT examples/block.bdf
TYPE "SNOWFLAKE" 24 24 230 230 230
SAVE snowflake.ppm
EXIT
```

`examples/snowflake.lsys` holds the axiom, the number of rules and the rules:

```
F--F--F
1
F F+F--F+F
```

## Commands

| Command | Effect |
|---|---|
| `NEW <width> <height> <r> <g> <b>` | Create an image filled with one color |
| `LOAD <file>` | Load a binary PPM (P6) image |
| `SAVE <file>` | Save the current image as PPM |
| `LSYSTEM <file>` | Load an L-system |
| `DERIVE <steps>` | Print the string after the given number of rewriting steps |
| `TURTLE <x> <y> <step> <angle> <turn> <steps> <r> <g> <b>` | Derive the L-system and draw it, starting at (x, y) |
| `FONT <file>` | Load a BDF bitmap font |
| `TYPE "<text>" <x> <y> <r> <g> <b>` | Write text on the image |
| `BITCHECK` | Report pixels where an isolated bit is easy to misread |
| `UNDO`, `REDO` | Step through the history |
| `EXIT` | Quit |

The origin is in the bottom-left corner and angles are in degrees, counter-clockwise.

In a derived string, `F` draws a line, `+` and `-` turn left and right, and `[` and `]` save and restore the turtle's position. Other symbols only take part in the rewriting.

## How it works

| Module | Responsibility |
|---|---|
| `lsystem` | Loads the rules and rewrites the string. Each step measures the result first, then fills one exact-size buffer |
| `turtle` | Turns the string into lines, using a growable stack for `[` and `]` |
| `image` | RGB pixels, PPM input and output, Bresenham line drawing |
| `font` | Parses BDF fonts and draws text |
| `history` | Undo and redo stacks of deep-copied states |
| `bitcheck` | Slides a 4-bit window over the pixel data |
| `shell` | Parses commands and dispatches them through a table |

**Trade-off:** every change stores a full copy of the state. This keeps undo simple and reliable, but memory grows with the image size and the number of changes. Storing only the differences would be the next step.

## Tests

```sh
make test      # unit tests and scripted sessions
make memcheck  # the same tests under Valgrind
```

Both run on every push through GitHub Actions.

## Background

This started as an assignment for the first-year C programming course at POLITEHNICA Bucharest. It was later split into modules, with input validation, tests, the `NEW` command and several bug fixes.
