# Arduino Projects

Personal collection of Arduino sketches, wiring notes, and diagrams.

## Projects

| Project | Board | Description |
|---------|-------|-------------|
| [plant_dancer](./plant_dancer/) | Uno | Strobe + vibration “dancing plant” illusion |

## Layout

Each project lives in its own folder:

```
sketch_jul13b/          ← this repo
├── README.md
└── plant_dancer/
    ├── sketch_jul13b.ino
    └── *.html            ← wiring / breadboard / schematic diagrams
```

New projects: add a folder named after the project, put the `.ino` (and any docs/diagrams) inside it.

## Plant Dancer

Creates a visual aliasing illusion: a plant on a vibration motor appears to “dance” under a timed WS2812 strobe.

### Hardware

- Arduino Uno
- KY-040 rotary encoder (strobe rate + motor strength)
- WS2812 RGB LED ring (`DI` / `SW` / `GND`)
- Vibration motor (hollow-cup or pancake) via NPN transistor
- 1kΩ (transistor base), 330–470Ω (WS2812 data), flyback diode, optional bulk cap

### Controls

| Action | Effect |
|--------|--------|
| Click encoder | Toggle **STROBE** / **MOTOR** mode |
| Turn dial | Adjust active setting |

### Quick wiring

| Part | Connection |
|------|------------|
| Encoder | CLK→D2, DT→D3, SW→D4, +→5V, GND→GND |
| WS2812 | DI←330–470Ω←D8, SW→5V, GND→GND |
| Motor | D5→1k→NPN base; Motor+→5V; Motor−→collector; E→GND; diode across motor |

Do **not** drive the motor from an Arduino pin. Connect WS2812 data to **DI**, not **DO**.

### Setup

1. Install **Adafruit NeoPixel** from the Arduino Library Manager.
2. Open `plant_dancer/sketch_jul13b.ino`.
3. Set `LED_COUNT` to match your ring (8 / 12 / 16 / 24…).
4. Board: **Arduino Uno** → upload.

### Diagrams

Open these HTML files in a browser:

- [`circuit_diagram.html`](./plant_dancer/circuit_diagram.html) — overview wiring
- [`breadboard_diagram.html`](./plant_dancer/breadboard_diagram.html) — breadboard layout
- [`schematic_from_breadboard.html`](./plant_dancer/schematic_from_breadboard.html) — schematic
- [`circuit_diagram_high_power.html`](./plant_dancer/circuit_diagram_high_power.html) — pancake motor + WS2812 variant
