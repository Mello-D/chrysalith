# ui/

CHRYSALITH's screens and controls, drawn with fm1-base's calls (`cv_begin`, `cv_rect`, `cv_line`, `cv_text`, `cv_blit`)
and read through `plat.h` (`plat_enc`, `plat_buttons`, `plat_keys`, `plat_lights`).

- The play page: KNOB 1..4 are LATTICE (a choice), AGE, IMPURITY, HEAT of the selected track, over its lattice; NEW SEED, GROW and track select.
  Nothing else: the complexity stays in `crystal/`.
- The crystal view: a hex-grid automaton (or diffusion-limited aggregation) on the 240 x 240 screen, a crystal for each
  track; each note played grows it, neighbours meet at grain boundaries, strain shows as cracks. Seeded from the
  track's CRS_DISPLAY stream, so an idea always grows the same picture.
