import csv
import threading
import time
from pathlib import Path

import matplotlib.pyplot as plt
import serial

# 1. THE SETUP
arduino_port = "COM3"  # Match Tools -> Port in Arduino IDE
baud_rate = 115200     # Matches Serial.begin(115200)
output_csv = Path("data/jump_data.csv")

print("Connecting to the biomechanical force plate...")
try:
    ser = serial.Serial(arduino_port, baud_rate, timeout=0.2)
except serial.SerialException as exc:
    print(f"Could not open {arduino_port}: {exc}")
    print("Tip: Close Arduino IDE Serial Monitor first.")
    raise SystemExit(1)

times = []
forces = []
output_csv.parent.mkdir(parents=True, exist_ok=True)

stop_event = threading.Event()


def wait_for_enter() -> None:
    try:
        input()
        stop_event.set()
    except EOFError:
        pass


# 2. THE DATA COLLECTION LOOP
try:
    time.sleep(2.0)  # Wait for Mega auto-reset
    ser.reset_input_buffer()
    threading.Thread(target=wait_for_enter, daemon=True).start()
    print("Recording! Click in the Terminal and press ENTER to stop and open the graph.\n")

    with output_csv.open("w", newline="", encoding="utf-8") as f:
        writer = csv.writer(f)
        writer.writerow(["time_s", "fz_raw_n"])

        while not stop_event.is_set():
            raw_line = ser.readline().decode("utf-8", errors="ignore").strip()
            if not raw_line:
                continue
            if raw_line.startswith("#"):
                print(f"[Arduino] {raw_line}")
                continue
            if raw_line == "time_s,fz_raw_n":
                continue

            parts = raw_line.split(",")
            if len(parts) != 2:
                continue

            try:
                t_val = float(parts[0])
                force_val = float(parts[1])
            except ValueError:
                continue

            if times and t_val <= times[-1]:
                continue

            # Saves EVERY sample automatically (no copying needed)
            times.append(t_val)
            forces.append(force_val)
            writer.writerow([f"{t_val:.4f}", f"{force_val:.2f}"])

            # Prints every 25th sample just so you can watch it run
            if len(forces) == 1 or len(forces) % 25 == 0:
                print(f"Samples: {len(forces)} | t={t_val:.3f}s | Force={force_val:.2f} N")

except KeyboardInterrupt:
    print("\nStopped with Ctrl+C.")
finally:
    ser.close()

# 3. THE GRAPHING ENGINE (Runs only AFTER recording stops)
print(f"\nRecording stopped. Saved {len(forces)} samples -> {output_csv}")
if not forces:
    print("No valid data captured. Confirm SIMULATE_SENSOR=true is uploaded and Serial Monitor is closed.")
else:
    print("Opening graph...")
    plt.style.use("dark_background")
    plt.plot(times, forces, color="cyan", linewidth=1.8)
    plt.title("Takeoff Ground Reaction Force (Simulated)")
    plt.xlabel("Time (s)")
    plt.ylabel("Force (N)")
    plt.grid(True, alpha=0.3)
    plt.tight_layout()
    plt.show()