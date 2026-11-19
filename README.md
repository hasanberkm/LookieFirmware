<p align="center">
  <img src="firmware/assets/lookie-logo.svg" alt="Lookie" width="420">
</p>

# Lookie

**English** | [Türkçe](README.tr.md)

Lookie is a do-it-yourself head tracker for driving and flight simulators.
It is built from an **ESP32-C3** microcontroller and a **GY-87 (MPU6050)** motion
sensor board. The PC recognizes the device as a standard **Bluetooth gamepad**, so
you do not need to install any software on the PC. You only need to bind the
device's axes to the "look left/right" and "look up/down" controls in the game.

The project was developed and tuned with Euro Truck Simulator 2 and American
Truck Simulator. It also works with any other game that lets you control the
view direction with a joystick axis.

## Contents

- [How it works](#how-it-works)
- [Features](#features)
- [Hardware](#hardware)
- [Installation](#installation)
- [Usage](#usage)
- [Configuration](#configuration)
- [Windows app](#windows-app)
- [Game setup](#game-setup)
- [Serial commands](#serial-commands)
- [Troubleshooting](#troubleshooting)
- [Project structure](#project-structure)
- [License](#license)

## How it works

1. The firmware reads the gyroscope and accelerometer of the MPU6050 100 times
   per second.
2. A Madgwick filter combines the two signals and calculates the
   three-dimensional orientation of the head.
3. The firmware splits the head movement since the last recenter into yaw
   (left-right), pitch (up-down) and roll (tilt) angles.
4. The angles are smoothed, passed through a deadzone and converted into gamepad
   axis values according to the configured sensitivity.
5. The axis values are sent to the PC over Bluetooth Low Energy (BLE HID) 50
   times per second.

The firmware measures yaw around true vertical rather than around the sensor's
own axis. As a result, a head turn is detected correctly even when the sensor
sits tilted on a headband or a cap.

## Features

- The device calculates the absolute orientation of the head by fusing gyroscope
  and accelerometer data.
- Chair compensation automatically corrects the drift that a swivel chair causes
  when it turns together with your body. Glances and mirror checks are not
  affected by this correction.
- All routine operations are performed with two buttons and an LED. You do not
  need a PC to recenter, to set the straight-ahead view, to adjust the up-down
  sensitivity or to reset these settings.
- Settings and calibration values are stored in flash memory and survive a power
  cycle.
- The device runs on a rechargeable Li-Po battery and charges over USB-C. The
  [`firmware/enclosure/`](firmware/enclosure/) folder contains a case design that you can print on
  a 3D printer.
- A helper script makes the camera in ETS2 and ATS follow the head one to one,
  using absolute angles.

## Hardware

### Bill of materials

| Qty | Part | Purpose |
|---|---|---|
| 1 | 3.7 V 1000 mAh Li-Po battery | It powers the device. |
| 1 | TP4056 Type-C charging module | It charges the battery over USB-C and protects it against over-discharge. |
| 1 | XL6009 DC-DC boost converter | It raises the battery voltage to the 5.0 V that the ESP32-C3 board expects. |
| 1 | 220 µF 16 V electrolytic capacitor | It smooths the 5 V supply at the input of the ESP32-C3 board. |
| 1 | On/off switch | It disconnects the battery from the rest of the circuit. |
| 2 | Push buttons | One button recenters the view and the other adjusts it. Both use the internal pull-up resistors, so no external resistors are needed. |
| 1 | ESP32-C3 Mini | This is the main controller. On most boards the onboard LED is connected to GPIO8 and lights up when the pin is LOW; the firmware uses it for feedback. |
| 1 | MPU6050 + HMC5883L/QMC5883 + BMP180 (10DOF) sensor board | This board is sold as GY-87. The firmware uses the MPU6050. The magnetometer is optional and disabled by default, and the BMP180 barometer is not used. |

### Wiring diagram

<p align="center">
  <img src="firmware/assets/wiring.svg" alt="Lookie wiring diagram" width="900">
</p>

**Power circuit**

| From | To | Note |
|---|---|---|
| Li-Po (+) | TP4056 B+ | |
| Li-Po (−) | TP4056 B− | |
| TP4056 OUT+ | On/off switch → XL6009 IN+ | The switch interrupts the positive line. |
| TP4056 OUT− | XL6009 IN− | |
| XL6009 OUT+ | ESP32-C3 5V | Set the output to 5.0 V before you connect it. |
| XL6009 OUT− | ESP32-C3 GND | |
| 220 µF capacitor (+) / (−) | ESP32-C3 5V / GND | Pay attention to the polarity of the capacitor. |

**Sensor and buttons**

| From | To | Note |
|---|---|---|
| Sensor VCC | ESP32-C3 3V3 | The sensor board is powered from the 3.3 V output of the ESP32-C3. |
| Sensor GND | ESP32-C3 GND | |
| Sensor SDA | ESP32-C3 GPIO2 | I2C data line. |
| Sensor SCL | ESP32-C3 GPIO3 | I2C clock line. |
| Recenter button | ESP32-C3 GPIO5 and GND | |
| Adjust button | ESP32-C3 GPIO6 and GND | |

All GND points are connected together.

> [!WARNING]
> - Use a multimeter to set the XL6009 output to **5.0 V** before you connect it
>   to the ESP32-C3. A higher voltage can damage the board.
> - **Never plug a USB cable into the ESP32-C3 while the switch is on.** The 5 V
>   from USB would then meet the output of the XL6009. Turn the switch off before
>   you connect the board to a computer for programming.
> - Charge the battery only through the USB-C port of the TP4056, and keep the
>   switch off while it is charging.

You can change the pin assignments with the `I2C_SDA`, `I2C_SCL`,
`RECENTER_BTN_PIN`, `ADJUST_BTN_PIN` and `STATUS_LED_PIN` settings in
[`config.h`](firmware/config.h). Setting a button pin to `-1` disables that button.

On the sensor board, the magnetometer and the barometer are connected to the
auxiliary I2C bus of the MPU6050. At boot, the firmware enables the **I2C bypass**
mode of the MPU6050 so that it can reach these sensors over the main bus. If the
magnetometer is enabled but cannot be found, the firmware scans the I2C bus and
prints every address that responds.

The [`firmware/enclosure/`](firmware/enclosure/) folder contains a 3D-printable case for all of these
parts. Its assembly guide is written in Turkish.

## Installation

### Requirements

The project has been tested with the following software versions:

| Component | Tested version | Note |
|---|---|---|
| esp32 board package | 3.3.11 | You install it from the Boards Manager in the Arduino IDE. |
| Adafruit MPU6050 | 2.2.9 | It requires Adafruit Unified Sensor (1.1.15) and Adafruit BusIO (1.17.4). |
| Adafruit QMC5883P Library | 1.0.2 | It is required to compile the project even when the magnetometer is disabled. |
| ESP32-BLE-Gamepad (lemmingDev) | 0.7.3 | It installs NimBLE-Arduino (2.5.1) as a dependency. |

The `Wire` and `Preferences` libraries are included with the ESP32 core.

### Uploading with the Arduino IDE

1. Install the **esp32** board package from the Boards Manager.
2. Install the libraries listed above from the Library Manager.
3. Select **ESP32C3 Dev Module** as the board.
4. Set **USB CDC On Boot** to **Enabled** so that you can see the serial output.
5. Open `firmware/firmware.ino` and upload it to the board. The Arduino IDE
   requires the sketch folder to have the same name as the `.ino` file, so do not
   rename the `firmware` folder or the file.

### Uploading with arduino-cli

The following command compiles the project:

```bash
arduino-cli compile --fqbn esp32:esp32:esp32c3:CDCOnBoot=cdc firmware
```

The following command uploads the compiled project to the board. Replace `COM3`
with the port that the board is connected to:

```bash
arduino-cli upload -p COM3 --fqbn esp32:esp32:esp32c3:CDCOnBoot=cdc firmware
```

## Usage

### First power-on

1. Switch the device on while it lies still on a surface such as a desk, and do
   not move it for a few seconds. The firmware calibrates the gyroscope for 2
   seconds at every boot. It repeats the calibration if it detects movement. If
   it never finds a still moment, it uses the value that was previously saved with
   the serial `g` command.
2. The device centers itself automatically after about 3 seconds.
3. Pair **"Lookie"** in the Windows Bluetooth settings. You can change
   this name with the `DEVICE_NAME` setting in `config.h`.
4. Put the device on, look straight ahead and press the recenter button once.

### Buttons and LED

| Action | Result |
|---|---|
| Press and release the recenter button. | The direction you are looking at becomes the new center. The center is captured 0.3 seconds after the button is released, once your hand is away and your head has settled. |
| Hold the recenter button for 3 seconds. | The up-down view and sensitivity return to the default values in `config.h`. The LED blinks three times to confirm this. |
| Hold the adjust button and tilt your head up or down. | The up-down view that you see when looking straight ahead moves. You can see the change in the game immediately. |
| Hold the adjust button and tilt your head toward a shoulder. | Tilting toward the right shoulder increases the up-down sensitivity, and tilting toward the left shoulder decreases it. Every 20 degrees of tilt doubles or halves the sensitivity. You will feel the new sensitivity after you release the button. |
| Release the adjust button. | The view and the sensitivity are saved to flash memory. The LED blinks once to confirm this. |

The LED stays on for as long as the adjust button is held.

## Configuration

All settings are located in [`config.h`](firmware/config.h). The first section of the
file, **user settings**, contains the settings that most users will want to
change. You will rarely need to change the settings in the hardware and advanced
sections.

Most user settings can also be changed while the device is running, from the
[Windows app](#windows-app) or the serial port, and are then stored in the
device's flash memory. For these settings, the values in `config.h` are only the
defaults: a change in `config.h` takes effect after you press **Defaults** in the
app. The settings that stay fixed in the firmware are `YAW_RANGE_DEG`, the
`*_INVERT` settings, `SEND_ROLL`, `ROLL_RANGE_DEG`, the `ADJUST_*` settings, the
pins and the advanced settings; after you change one of them, you need to upload
the firmware to the board again.

### Left-right sensitivity (yaw)

The firmware passes the left-right head angle through a response curve before it
sends it to the game. Small head turns near the center are passed on one to one,
so glances at the road and the mirrors feel natural. Larger head turns are
amplified, so you can look out of the side window or at the back of the trailer
while your eyes can still see the screen.

| Head turn | View in the game |
|---|---|
| 15° | 15° |
| 30° | 68° |
| 40° | 128° |
| 45° | 158° |
| 49° | 180° |

| Setting | Default | Description |
|---|---|---|
| `YAW_LINEAR_DEG` | `15` | This setting defines the range on either side of the center in which the view follows the head one to one. |
| `YAW_BLEND_DEG` | `15` | Beyond the one-to-one range, the sensitivity rises smoothly over this many degrees of head turn, so the view never jumps. |
| `YAW_FAR_GAIN` | `6` | Beyond the transition, every degree of head turn turns the view by this many degrees. A larger value lets you look behind with a smaller head turn. The value `1.0` turns the curve off. |
| `YAW_RANGE_DEG` | `180` | This setting defines the view angle in the game at which the axis reaches full deflection. If you use the ETS2/ATS script, the script must use the same value (`-YawRangeDeg`, default `180`). |

The firmware calculates the axis value with the formula
(curve(head angle) − `AXIS_DEADZONE_DEG`) / `YAW_RANGE_DEG` and limits the result
to the range from −1 to +1.

### Up-down sensitivity (pitch)

| Setting | Default | Description |
|---|---|---|
| `PITCH_RANGE_DEG` | `3000` | This setting defines the head nod, in degrees, that is required for full axis deflection. A larger value reduces the sensitivity. The default value is high because ETS2 strongly amplifies up-down movement. |
| `PITCH_OFFSET_AXIS` | `-0.05` | This setting defines the axis value, between −1 and +1, that is sent while you look straight ahead. It lets the straight-ahead view show what you want instead of the game's own zero point. Negative values raise the view. |
| `ADJUST_VIEW_PER_DEG` | `0.005` | This setting defines how much each degree of nod changes the axis value while the adjust button is held. |
| `ADJUST_SENS_ROLL_DEG` | `20` | This setting defines the head tilt that doubles or halves the up-down sensitivity while the adjust button is held. |

`PITCH_RANGE_DEG` and `PITCH_OFFSET_AXIS` are only default values. You change both
values on the device with the adjust button, and the device stores them in flash
memory. For this reason, a change in `config.h` takes effect only after you
restore the defaults on the device. You can restore the defaults by holding the
recenter button for 3 seconds or by sending the serial `r` command.

The firmware calculates the up-down axis value with the formula
`PITCH_OFFSET_AXIS` + (head angle − `PITCH_DEADZONE_DEG`) / `PITCH_RANGE_DEG`.

### Deadzones

| Setting | Default | Description |
|---|---|---|
| `PITCH_DEADZONE_DEG` | `8` | Nods that stay within this angle on either side of the center are ignored, so the straight-ahead view stays steady during small movements. When the head passes this limit, the view starts moving smoothly from zero and does not jump. |
| `AXIS_DEADZONE_DEG` | `0.8` | This setting does the same for the left-right and roll axes. It prevents small jitter around the center from changing the axis value. |

### Chair compensation (auto-center)

When you sit in a swivel chair, the chair turns together with your body while
you press the pedals or change gear. The sensor correctly detects this movement
as a head turn. As a result, the view slowly drifts to one side and you have to
recenter the device. A 21-minute driving test measured a drift of about 1.2
degrees per minute in a swivel chair. Most of this drift occurred in sudden
steps of 1 to 3.6 degrees. In a fixed chair, the drift dropped to about 0.4
degrees per minute. During the test, the user recentered by hand whenever the
view had drifted by 3 to 7 degrees.

Chair compensation slowly pulls the center toward the direction you are looking
at while your head stays calm near the center. Glances and mirror checks usually
fall between 10 and 90 degrees, so they remain outside the working window and are
not affected by the correction. In a simulation on the recorded driving data, the
median remaining offset dropped from 3.3 degrees to 0.6 degrees. For the worst
10 percent of the time, the offset dropped from 5.4 degrees to 1.8 degrees.

| Setting | Default | Description |
|---|---|---|
| `AUTOCENTER_ENABLE` | `1` | This setting enables chair compensation. The value `0` disables the feature. The serial `a` command turns the feature on and off while the device is running. |
| `AUTOCENTER_WINDOW_DEG` | `8` | Compensation only works while the head is within this angle on either side of the center. This value should be smaller than your shortest glances. |
| `AUTOCENTER_TAU` | `15` | This time constant, in seconds, defines how fast the compensation works. A smaller value makes the compensation stronger, but a look held inside the window also drifts toward the center faster. A value of 10 gives stronger compensation, and a value of 30 gives gentler compensation. |
| `AUTOCENTER_MAX_DPS` | `5` | This setting defines the rotation speed, in degrees per second, below which the head counts as calm. |
| `AUTOCENTER_CALM_MS` | `1000` | This setting defines how long, in milliseconds, the head must stay calm before the compensation starts. |

This feature has a trade-off. If you look at a point inside the window for a long
time, the view slowly drifts toward that point. For example, if you hold a
5-degree look for 10 seconds, the view drifts by about 2.4 degrees. The view
returns to its original position by itself once you turn your head back to the
center. If this behavior bothers you, you can raise `AUTOCENTER_TAU` to a value
between 20 and 30 or make the window narrower.

### Recentering

| Setting | Default | Description |
|---|---|---|
| `RECENTER_SETTLE_MS` | `300` | This setting defines how many milliseconds after the release of the recenter button the center is captured. Pressing a button on your head turns the head by about 2 degrees, so the orientation at the moment of the press is not used. |
| `BOOT_CENTER_MS` | `3000` | This setting defines how many milliseconds after power-on the first automatic recenter takes place. |
| `RESET_HOLD_MS` | `3000` | This setting defines how long the recenter button must be held to restore the default up-down view and sensitivity. |

### Smoothing (One Euro filter)

| Setting | Default | Description |
|---|---|---|
| `SMOOTH_MIN_CUTOFF` | `0.6` | This setting defines the cutoff frequency, in hertz, that is used while the head is still. A smaller value makes the view calmer at rest but adds a little lag. |
| `SMOOTH_BETA` | `0.04` | This setting defines how much the cutoff frequency rises with movement speed. A larger value reduces the lag during fast turns. |
| `SMOOTH_D_CUTOFF` | `1.0` | This setting defines how strongly the speed estimate itself is smoothed. You will rarely need to change it. |

### Directions and roll

| Setting | Default | Description |
|---|---|---|
| `YAW_INVERT`, `PITCH_INVERT`, `ROLL_INVERT` | `1`, `0`, `0` | These settings reverse an axis when a view direction works the wrong way in the game. |
| `SEND_ROLL` | `0` | The value `1` sends head tilt on the RZ axis. This setting changes the HID descriptor of the device. Windows then sees the device as a new controller, and you need to redo the axis bindings in the game. |
| `ROLL_RANGE_DEG` | `45` | This setting defines the head tilt that is required for full roll deflection. |

### Hardware settings

| Setting | Description |
|---|---|
| `I2C_SDA`, `I2C_SCL`, `*_BTN_PIN`, `STATUS_LED_PIN` | These settings define the sensor, button and LED pins. The default assignments are listed in the [Wiring diagram](#wiring-diagram) section. |
| `DEVICE_NAME`, `MANUFACTURER_NAME` | These settings define the name that appears in the Bluetooth settings. |
| `IMU_MAP_X`, `IMU_MAP_Y`, `IMU_MAP_Z` | These settings rotate the sensor axes from the mounting orientation of the board into the head frame. The values `+1`, `+2` and `+3` stand for the +X, +Y and +Z axes, and negative values stand for the opposite directions. The mapping must be a proper rotation, so if you swap two axes, you also need to reverse the sign of one of them. |
| `HEAD_RIGHT_AXIS` | This setting defines the sensor axis that points to the wearer's right. The firmware uses this axis to calculate the forward direction during a recenter. |

### Advanced settings

| Setting | Default | Description |
|---|---|---|
| `UPDATE_RATE` | `100` | This setting defines how many times per second the sensor fusion runs. |
| `REPORT_RATE` | `50` | This setting defines how many reports per second are sent over Bluetooth. The value is kept below the fusion rate because more frequent reports can fill the Bluetooth queue and delay the view. If you notice stutter, you can lower the value to 30. |
| `MADGWICK_BETA` | `0.1` | This setting defines how strongly the accelerometer corrects the pitch and roll angles. |
| `GYRO_*` | | These settings control the gyroscope calibration at boot and the bias tracking during operation. The comments in `config.h` explain them in detail. |
| `USE_MAG` | `0` | This setting enables heading correction with the magnetometer. The feature is disabled on purpose, because the magnets in headphone speakers and the electronics on a desk disturbed the magnetic field enough to drag the view. Chair compensation and the recenter button correct the slow yaw drift instead. |
| `DEBUG_SERIAL` | `1` | This setting prints the yaw, pitch and roll angles to the serial port 10 times per second. |

## Windows app

The Lookie app shows the live head angles and lets you change the settings
while the device is running, without uploading new firmware. It talks to the
device over the same Bluetooth connection that the game uses, so you do not need
to pair anything else.

![Lookie app](https://raw.githubusercontent.com/hasanberkm/LookieApp/main/assets/app.png)

### Running the app

1. Pair the device in the Windows Bluetooth settings (see [First power-on](#first-power-on)).
2. Start `Lookie.exe`. The app finds the paired device by itself and shows
   **Connected** in the title area.
3. Move a slider. The device applies the new value immediately, so you can try
   it in the game right away.
4. Press **Save** to store the settings in the device's flash memory. Unsaved
   changes are lost when the device restarts. **Revert** reloads the saved
   settings, and **Defaults** loads the values from `config.h`.

The left side of the window shows the live view: the grey needle is the head
direction, the teal needle is the view sent to the game, and the values below
show every angle and the current chair compensation correction. The
**Recenter** and **Gyro calibration** buttons do the same as the recenter button
and the serial `g` command.

The app supports English and Turkish and follows the language and the light or
dark theme of Windows.

### Building the exe

The app has its own repository,
[LookieApp](https://github.com/hasanberkm/LookieApp). Its README explains how
to run it from source, build `Lookie.exe` and publish updates.

## Game setup

### Windows

1. Pair the device in the Windows Bluetooth settings.
2. Open the `joy.cpl` (Game Controllers) window and check that the axes move.
3. Do not run **"Calibrate"** in this window. If Windows stores a narrow range,
   an axis reaches its limit even with the smallest movement.

### Euro Truck Simulator 2 and American Truck Simulator

The joystick "Look" axes in ETS2 and ATS control the rotation speed of the camera
instead of its angle. For this reason, the camera keeps rotating when your head
stays turned by a few degrees. The
[`tools/ets2-headtracking.ps1`](https://github.com/hasanberkm/LookieApp/blob/main/tools/ets2-headtracking.ps1) script connects the
device to the TrackIR input of the game instead. This input expects absolute
angles, so the camera follows your head one to one.

1. Open Options → Controls in the game. Bind "Look left/right" to the **RX**
   axis of the device and "Look up/down" to the **RY** axis. The script finds the
   device through these bindings.
2. Close the game. The game overwrites any changes made while it is running when
   it exits.
3. Run the following command in the LookieApp folder (`Desktop/`):

   ```bash
   powershell -ExecutionPolicy Bypass -File tools\ets2-headtracking.ps1
   ```

4. Start the game. The camera now follows your head according to the
   left-right curve: small head turns are passed on one to one, and larger turns
   are amplified so that you can look behind the truck. The "Look" bindings
   remain visible in the Controls menu, but they no longer rotate the camera.

Notes on using the script:

- If a direction works the wrong way, run the script again with the
  `-InvertYaw` or `-InvertPitch` parameter.
- If you have changed `YAW_RANGE_DEG`, pass the same value to the script with
  the `-YawRangeDeg` parameter.
- If you used the script with an earlier firmware version (which used 90
  degrees), run it again after updating the firmware. Otherwise every look will
  only be half as large.
- Do not change the `-PitchRangeDeg` parameter, because the up-down sensitivity
  is adjusted on the device.
- Add the `-Ats` parameter for American Truck Simulator.
- If you reset the Controls settings to their defaults, you need to run the
  script again.
- To undo the change, copy the `controls.sii.bak_headtracker` file in the
  profile folder over the `controls.sii` file.
- When the device disconnects (because of an upload, an empty battery or a
  restart), ETS2 pauses the game. In this case, press `Esc` to continue and press
  the recenter button.

### Other games

Bind the look axes in the game's control settings to the RX (left-right) and RY
(up-down) axes of the device. If you want a complete setup with six degrees of
freedom (6DOF), you can consider opentrack as an alternative.

## Serial commands

The serial port runs at 115200 baud and is provided for development and
debugging. Normal use does not require the serial port.

| Key | Function |
|---|---|
| `c` | The command recenters the device. |
| `r` | The command restores the default up-down view and sensitivity. |
| `g` | The command runs a gyroscope calibration and saves the result. The device must stay still for 2 seconds during the calibration. |
| `m` | The command starts a magnetometer calibration if the magnetometer is enabled. The device must be rotated in every direction for 20 seconds. |
| `x` | The command deletes all calibration data. |
| `s` | The command shows the state of the Bluetooth connection. |
| `a` | The command turns chair compensation on or off. The change is not saved until you save the settings in the app. |
| `d` | The command prints the raw sensor stream (gyroscope, accelerometer and magnetometer) 50 times per second. |

## Troubleshooting

| Symptom | Likely cause and solution |
|---|---|
| The view drifts to one side over time. | The most likely cause is a swivel chair turning underneath you. Check that chair compensation is enabled (`AUTOCENTER_ENABLE 1`). Lower `AUTOCENTER_TAU` if you want stronger compensation. If your chair has a rotation lock, using it also reduces the drift. |
| The up-down axis jumps to its limit at the smallest head turn. | The board is mounted in a different orientation than the `IMU_MAP_*` settings expect, so the left-right movement ends up in the up-down formula. Watch the `G:` values on the serial port with `DEBUG_SERIAL 1` and find out which raw gyro axis changes for each real movement. Then correct the `IMU_MAP_X/Y/Z` settings. When you swap two axes, you also need to reverse the sign of one of them (for example `1, -3, 2`). A plain swap (`1, 3, 2`) creates a mirror image and breaks the up-down axis. This setting does not require a new calibration. |
| Nodding is detected as a tilt. | The `HEAD_RIGHT_AXIS` setting points to the wrong axis. |
| A view direction works the wrong way in the game. | Change the `YAW_INVERT`, `PITCH_INVERT` or `ROLL_INVERT` setting. If you use the ETS2 script, run it again with the `-InvertYaw` or `-InvertPitch` parameter. |
| An axis hits its limit although the angles on the serial port are correct. | Windows has stored an old axis calibration with a narrow range. Open the device's Properties → Settings tab in the `joy.cpl` window and press "Reset to default". The calibration is stored in the `HKCU\System\CurrentControlSet\Control\MediaProperties\PrivateProperties\DirectInput\VID_E502&PID_BBAB\Calibration` registry key. The [`tools/joy-calibration-backup.reg`](https://github.com/hasanberkm/LookieApp/blob/main/tools/joy-calibration-backup.reg) file is a backup of the author's earlier entry, kept for reference. |
| The view drifts continuously right after power-on. | The device was switched on while it was moving, so the gyroscope calibration is wrong. Switch the device on again while it lies still, or save a calibration once with the serial `g` command while the device lies on a desk. |

## Project structure

| File | Contents |
|---|---|
| [`firmware.ino`](firmware/firmware.ino) | This is the Arduino entry point, and it only calls the `tracker` object. |
| [`HeadTracker.cpp`](firmware/HeadTracker.cpp) | This file contains the fixed-rate main loop, recentering, chair compensation, the buttons and the serial menu. |
| [`IMU.cpp`](firmware/IMU.cpp) | This file reads the MPU6050 and the magnetometer, configures the I2C bypass, runs the Madgwick 6DOF filter and tracks the gyro bias. |
| [`Calibration.cpp`](firmware/Calibration.cpp) | This file stores the gyro bias, the magnetometer calibration and the up-down view settings in flash memory. |
| [`BleGamepadManager.cpp`](firmware/BleGamepadManager.cpp) | This file converts angles into axis values and sends the Bluetooth reports. |
| [`Settings.cpp`](firmware/Settings.cpp) | This file keeps the settings that can be changed while the device is running and stores them in flash memory. |
| [`AppLink.cpp`](firmware/AppLink.cpp) | This file provides the Bluetooth service that the Windows app uses. |
| [`config.h`](firmware/config.h) | This file contains all project settings and the defaults of the runtime settings. |
| [LookieApp](https://github.com/hasanberkm/LookieApp) | The Windows app (Python) is in its own repository, together with the ETS2/ATS script and a backup of a Windows axis calibration entry (`tools/`). |
| [`firmware/enclosure/`](firmware/enclosure/) | This folder contains the OpenSCAD source and the STL files of the 3D-printable case. |
| [`firmware/assets/`](firmware/assets/) | This folder contains the logo and the wiring diagram. |

The comments in the source code are written in Turkish.

## License

This project is licensed under the **GNU General Public License v3.0**. The full
text of the license is in the [`LICENSE`](LICENSE) file.

You may use, modify and redistribute the project. If you distribute the project
or a modified version of it, you must release the source code under the same
license.

The Madgwick filter in `IMU.cpp` is adapted from the Arduino MadgwickAHRS library
(© S.O.H. Madgwick), which is also distributed under the GNU GPL.
