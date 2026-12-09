# esp32-smart-access-vault
ESP32-based embedded security vault featuring 4x4 keypad authentication, NVS Flash PIN storage, servo deadbolt lock, brute-force lockout, and MPU6050 accelerometer tamper detection.
# 🔐 ESP32 Smart Access Vault & Anti-Tamper System

An embedded security vault firmware built on the **ESP32** featuring keypad PIN authentication, non-volatile Flash credential storage, motorized deadbolt locking, brute-force lockout protection, and real-time 3-axis accelerometer tamper detection.

🔗 **[Live Interactive Wokwi Simulation](https://wokwi.com/projects/482924063140304897)**

---

## ✨ Key Features
* **Multi-State Security Finite State Machine (FSM):** Clean transitions between `LOCKED`, `UNLOCKED`, `SET_PIN`, `LOCKOUT`, and `TAMPER_ALARM` states.
* **Persistent Credential Storage (`Preferences.h`):** Allows authorized users to set a custom 4-to-6 digit PIN directly from the keypad, saved permanently in ESP32 NVS Flash memory across reboots.
* **Anti-Tamper Accelerometer Detection (`MPU6050`):** Continuously monitors 3-axis acceleration while armed; physical vibration, tilt, or impact immediately triggers an audio-visual siren until disarmed with the master PIN.
* **Brute-Force Protection:** Enforces a 15-second security lockout countdown after 3 consecutive failed PIN attempts.
* **Motorized Deadbolt & Telemetry UI:** Controls a servo locking mechanism and displays real-time system status on an I2C OLED display with dual LED indicators.

---

## 🛠️ Hardware & Simulation Components

| Component | Interface / Pin | Purpose |
| :--- | :--- | :--- |
| **ESP32 DevKit V1** | Core MCU | Runs FSM logic, I2C bus, PWM, and NVS Flash storage |
| **SSD1306 0.96" OLED** | I2C (`GPIO 21`, `22`) | Displays lock status, masked PIN entry, timers, and alerts |
| **MPU6050 IMU Sensor** | I2C (`GPIO 21`, `22`) | Detects physical tampering, vibration, and tilt (`> 14.0 m/s²`) |
| **4x4 Membrane Keypad** | Digital (`GPIO 13,12,14,27,26,25,33,32`) | PIN entry, lock/clear (`*`), submit (`#`), and PIN reset (`A`) |
| **Servo Motor** | PWM (`GPIO 18`) | Actuates mechanical deadbolt (`0°` Locked / `90°` Unlocked) |
| **Piezo Buzzer** | PWM (`GPIO 19`) | Keypress feedback, unlock chime, and tamper siren |
| **Red & Green LEDs** | Digital (`GPIO 4`, `GPIO 2`) | Armed/Locked (`Red`) and Unlocked (`Green`) visual indicators |

---

## 🚀 How to Use (Wokwi & Hardware)
1. **Unlock Vault:** Enter default PIN `2580` and press `#`.
2. **Change Password:** While `UNLOCKED`, press `A`, enter a new 4–6 digit PIN, and press `#` to save to Flash.
3. **Re-Lock:** Press `*` while unlocked.
4. **Test Tamper Alarm:** While `LOCKED`, click the `MPU6050` module in Wokwi and increase acceleration (`X/Y/Z > 1.5g`). Disarm with `PIN + #`.

