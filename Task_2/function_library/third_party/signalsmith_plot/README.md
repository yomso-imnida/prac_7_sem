# Signalsmith Plot

Source: https://github.com/Signalsmith-Audio/plot
Commit: 3c716a4dacb3efc65d43ebf59f6e575085b9207f
License: 0BSD (see LICENSE.txt)

Files: plot.h, LICENSE.txt

## Local modifications

- Added `<cstdint>` to `plot.h` for `uint8_t` support.
- Modified the CSS string stream in `plot.h` to inherit the output
  stream locale, ensuring deterministic SVG output across locales.