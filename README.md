# Dual-Rail Power Supply Using the 555 Timer

**A 555 astable driving a charge-pump inverter to make a negative rail from a single supply, with an Arduino rail monitor measuring symmetry and load regulation.**

[![Compile firmware](https://github.com/GSKverse/uni-06-555-dual-rail-power-supply/actions/workflows/compile.yml/badge.svg)](https://github.com/GSKverse/uni-06-555-dual-rail-power-supply/actions/workflows/compile.yml) ![Academic](https://img.shields.io/badge/Academic-project-4338ca) ![NE555](https://img.shields.io/badge/-NE555-1f2937) ![Analogue design](https://img.shields.io/badge/-Analogue%20design-6b7280) ![Arduino](https://img.shields.io/badge/-Arduino-00979D) ![License: MIT](https://img.shields.io/badge/license-MIT-green)

> **Original project: SRM Institute of Science and Technology, Feb–Mar 2018.** This repository documents the original design and adds a modern, reproducible implementation of its core engineering. Sections marked *original* describe the work as built; everything else is the re-implementation written for this portfolio. Contributor on the original project: Srirangapuri. The original build drove a fan load in place of the usual LED outputs.

![System architecture](docs/architecture.svg)

## Overview

Op-amp and analogue circuits often need a **split supply** (+V, 0, −V), but most benches and battery
packs give only a single positive rail. The classic low-cost answer is a 555 astable driving a
**charge-pump voltage inverter**: two capacitors and two diodes that pump charge the "wrong" way to
build a negative rail.

The original project built and tested this circuit and studied all three 555 modes. The
re-implementation adds the measurement the original could only do with a multimeter: an Arduino rail
monitor that logs oscillator frequency, both rail voltages, rail **symmetry** and **load regulation**
against the no-load reading.

### Key features

- 555 astable at ≈7 kHz driving the pump (R1 = R2 = 4.7 kΩ, C1 = 10 nF)
- Two-diode, two-capacitor charge-pump inverter
- Arduino measures frequency on INT0 and both rails through dividers
- Negative rail read through a mid-rail level shifter
- Auto-captures the no-load reference, then reports load regulation live
- Reports rail asymmetry, the characteristic weakness of charge pumps

## Signals

![Animated signal view](docs/signals.svg)

## How it works

**Astable frequency.** With R1 = R2 = R and C1 = C:

$$f = \frac{1.44}{(R_1 + 2R_2)C} = \frac{1.44}{3RC} \approx 7.0\ \text{kHz at } R = 4.7\ \text{k}\Omega,\ C = 10\ \text{nF}$$

Frequency matters here: the pump must switch fast enough that the reservoir capacitor does not
droop between pumps, but switching losses rise with frequency.

**Charge pump.** On the output's LOW half-cycle, C2 charges through D2 and dumps charge into C3 with
the opposite polarity; on the HIGH half-cycle D1 resets C2. The result is unregulated:

$$|{-V}| \approx V_{CC} - 2V_{diode}$$

so with 9 V in and Schottky diodes (0.3 V) expect about −8.4 V, and with silicon diodes (0.7 V)
about −7.6 V. **The negative rail always sags more under load than the positive rail**, because it
is reconstructed from pumped charge rather than drawn from the source. That asymmetry is exactly
what the monitor quantifies, and it is why this topology suits op-amp bias rails but not power loads.

**The three 555 modes** studied in the original project:

| Mode | Behaviour | Typical use |
|---|---|---|
| Astable | free-running oscillator | clock, pump drive, tone |
| Monostable | one output pulse per trigger | timers, debouncers |
| Bistable | set/reset flip-flop | latching switch |

## Hardware

### Bill of materials

| Qty | Component | Purpose |
|---|---|---|
| 1 | NE555 timer IC | Oscillator |
| 2 | R 4.7 kΩ | Timing network |
| 1 | C1 10 nF | Timing capacitor |
| 2 | C 100 µF electrolytic | Pump and reservoir |
| 2 | 1N5819 Schottky diodes | Charge-pump rectifier |
| 4 | Resistors for dividers (20 kΩ, 10 kΩ) | Rail sensing |
| 1 | Arduino Uno + 16×2 I²C LCD | Rail monitor |

### Schematic

![Schematic](docs/schematic.svg)

### Wiring

![Wiring diagram](docs/wiring.svg)

<details><summary>Pin map</summary>

| Arduino pin | Module | Module pin |
|---|---|---|
| `D2` | 555 + pump | OSC out (pin 3) |
| `A0` | 555 + pump | +V rail |
| `A1` | 555 + pump | −V divider |
| `A2` | 555 + pump | Mid-rail ref |
| `GND` | 555 + pump | GND |
| `5V` | LCD 16x2 I2C | VCC |
| `GND` | LCD 16x2 I2C | GND |
| `A4` | LCD 16x2 I2C | SDA |
| `A5` | LCD 16x2 I2C | SCL |

</details>

## Firmware


| Sketch | Target | Build size (avr-gcc -Os) |
|---|---|---|
| [`firmware/rail_monitor/rail_monitor.ino`](firmware/rail_monitor/rail_monitor.ino) | Arduino Uno (ATmega328P) | flash 8566 B (27%), RAM 532 B (26%) |

**Build**

```bash
arduino-cli core install arduino:avr
arduino-cli lib install "LiquidCrystal I2C"
arduino-cli compile --fqbn arduino:avr:uno firmware/rail_monitor
```

Every push is compiled automatically by GitHub Actions ([`compile.yml`](.github/workflows/compile.yml)).

### Serial output (115200 baud)

```text
time_ms,freq_hz,v_pos,v_neg,asymmetry_pct,reg_pos_pct,reg_neg_pct
6000,6985.2,8.942,-7.621,14.8,0.3,6.9
```

## Verification plan

| Test | Method | Pass criterion |
|---|---|---|
| Frequency | Scope pin 3 against the Arduino reading | Within 1 % of 1.44/(3RC) |
| No-load rails | Measure both rails unloaded | |−V| ≈ V+ − 2·V_diode |
| Load regulation | Load −V with 1 kΩ | Negative rail sags more than positive; logged |
| Ripple | Scope the −V rail AC-coupled | Ripple falls as C3 increases |

## Safety & limitations

The charge pump supplies only a few milliamps. Do not use it for motor or fan loads beyond brief demonstration; the original fan test loaded it heavily and the rail sags accordingly.

## Roadmap

- [ ] Add a 7905 regulator on the negative rail for a regulated −5 V
- [ ] Compare efficiency with an ICL7660 switched-capacitor converter
- [ ] Add the monostable and bistable demonstration circuits

## Repository layout

```text
.github/workflows/compile.yml
.gitignore
LICENSE
README.md
docs/architecture.svg
docs/schematic.svg
docs/signals.svg
docs/wiring.svg
firmware/rail_monitor/rail_monitor.ino
```

---

**UNI-06 · Academic Project** — ⬅️ Previous: [Sensor-Triggered Automated Drug Delivery System](https://github.com/GSKverse/uni-05-automated-drug-delivery-system) · 🏠 [All projects](https://github.com/GSKverse) · Next: [Digital Buck Converter for an Implantable Device](https://github.com/GSKverse/uni-07-digital-buck-converter-implant) ➡️


<sub>© 2026 Gudipudi Sravan Kumar · MIT License</sub>
