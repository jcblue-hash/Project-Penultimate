# Project Penultimate

Data acquisition and plotting pipeline for a DIY biomechanical force plate built with an **Arduino Mega 2560**, **HX711** load cell amplifier, and **Python**, designed to measure vertical ground reaction force (GRF) and rate of force development (RFD) in long jump takeoff and other explosive sports.

**Current status:** Pre-hardware software validation complete. The Arduino firmware and Python logger are tested over USB (`COM3`, `115200` baud) using a `250 Hz` simulated takeoff signal.

## Files
- **`force_plate.py`** — Connects to the Arduino (`115200` baud), logs every `time_s,fz_raw_n` reading to `data/jump_data.csv`, stops cleanly when you press **Enter**, and plots the force-time curve in Matplotlib after recording ends.
- **`Projectpenultimatearduino/`** — Arduino sketch streaming `250 Hz` CSV data with a built-in simulated takeoff mode (`SIMULATE_SENSOR`) for testing prior to hardware wiring.

## Requirements
- Python 3.14 with `pyserial` and `matplotlib` (`pip install pyserial matplotlib`)
- Arduino IDE with the `HX711` library

## Next Milestones
- Wire the load cell and HX711 amplifier to the Arduino Mega and switch `SIMULATE_SENSOR` to `false`.
- Calibrate readings to real Newtons using known weights (`COUNTS_PER_NEWTON`).
- Add biomechanical analysis metrics: contact time, peak GRF, vertical impulse, and RFD.
