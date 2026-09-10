# Tank Control System - Project Structure

## Components

### 1. **tank_main** - Main Orchestrator

**Purpose**: Central entry point that orchestrates all tank subsystems.

**Responsibilities**:

- Publishes high-level commands to the tank control system via ROS messages

**Publishing Topics**:

- `/tank/cmd` - Sends `TankCommand` messages to control the tank

**Demo Mode**:

- Enable with `demo_mode_enabled: true` parameter
- Automatically sends test commands (forward, right turn, left turn, stop)

### 2. **tank_msgs** - Shared ROS Messages

**Purpose**: Message contracts shared without depending on hardware code.

**Messages**:

- `TankCommand` - Normalized speed and turn command.

### 3. **tank_gpio** - GPIO Hardware Interface

**Purpose**: Low-level motor control for the tank.

**Subscribes To**:

- `/tank/cmd` - Receives `TankCommand` messages (speed, turn)

**Dependencies**:

- Launch files load hardware pin configuration from `tank_config/config/pins.yaml`.
- `tank_interfaces/tank_gpio/config/pins.yaml` is a standalone copy for direct
  `ros2 run` usage.
- Uses lgpio for GPIO and PWM control (via Linux /dev/gpiochip)

### 4. **tank_rc_receiver** - RC/UART Hardware Interface

**Purpose**: Reads ELRS Crossfire commands from the UART receiver and converts
them into normalized tank commands.

**Publishing Topics**:

- `/tank/cmd` - Publishes `TankCommand` messages derived from RC channels.

`tank_interfaces` is an organizational source directory, not a ROS package. It
contains the independent `tank_msgs`, `tank_gpio`, and `tank_rc_receiver`
packages.

## Communication Flow

```
 tank_main (TankOrchestrator) ----+
                                  |
tank_rc_receiver (ELRS/CRSF) -----+-- /tank/cmd (TankCommand)
                                  |
                                  v
tank_gpio (TankController / GPIO interface)
    |
    | calculate move and send pins voltage lvl
    |
    v
Motor Driver (L298N)
    |
    v
Tank Motors
```

## Building and Running

### Build the project:

```bash
cd ~/tank_ws
colcon build
```

### Source the workspace:

```bash
source install/setup.bash
```

### Hardware Setup (Optional - for real Raspberry Pi):
```bash
# Install lgpio library and ensure user belongs to gpio group
sudo apt install -y liblgpio-dev
sudo usermod -a -G gpio $USER
```

### ELRS/CRSF UART setup (Ubuntu on Raspberry Pi 4)

The receiver uses the primary UART at 420000 baud. On the verified Raspberry
Pi 4 installation with Ubuntu 26.04.1, the PL011 assigned to GPIO14/GPIO15 is
`/dev/ttyAMA0`; `/dev/serial0` is not created by that image. Check the device
names after every OS or Device Tree change instead of assuming an alias exists.

Wire the receiver with crossed UART signals and a common ground:

| ELRS receiver | Raspberry Pi 4 header |
| --- | --- |
| TX | GPIO15/RXD, physical pin 10 |
| RX (optional for the current read-only node) | GPIO14/TXD, physical pin 8 |
| GND | GND, for example physical pin 6 |

Use 3.3 V UART logic and configure the receiver for non-inverted CRSF output.
Do not connect a 5 V serial signal to the GPIO header.

On Ubuntu, UART boot settings live under `/boot/firmware`. Enable the UART in
`/boot/firmware/config.txt`:

```ini
enable_uart=1
```

For reliable 420000-baud operation on a Pi 4, the PL011 UART can be moved from
Bluetooth to GPIO14/GPIO15 by adding the following line. This disables onboard
Bluetooth:

```ini
dtoverlay=disable-bt
```

The UART must also be released from the Linux serial console. Locate the active
kernel command-line file before editing it. If `config.txt` contains, for
example, `os_prefix=current/`, the active file is
`/boot/firmware/current/cmdline.txt`; otherwise it is normally
`/boot/firmware/cmdline.txt`. Keep this file on one line and remove only the
UART console argument, such as `console=serial0,115200` or
`console=ttyAMA0,115200`. Keep `console=tty1`.

Ensure the ROS user can access serial devices, then reboot:

```bash
sudo usermod -a -G dialout $USER
sudo reboot
```

After reboot, verify the selected UART and check that it is no longer a console:

```bash
ls -l /dev/serial* /dev/ttyAMA* /dev/ttyS*
readlink -f /dev/serial0  # Only when this alias exists
cat /proc/cmdline
```

With `dtoverlay=disable-bt` on a Pi 4, select the resulting `/dev/ttyAMA0`
directly if `/dev/serial0` is absent. The project configuration uses
`/dev/ttyAMA0` for the verified Ubuntu 26.04.1 target. Test the receiver without
starting the motor controller:

```bash
ros2 launch tank_rc_receiver rc_receiver.launch.py
# In another sourced terminal:
ros2 topic echo /tank/cmd
```

### Run the complete system:

```bash
ros2 launch tank_main tank_system.launch.py
```

### Run tank_gpio standalone (using central config):

```bash
ros2 launch tank_gpio tank_controller.launch.py
```

### Publish manual commands:

```bash
ros2 topic pub --once /tank/cmd tank_msgs/msg/TankCommand "{speed: 1.0, turn: 0.0}"
```

## Adding New Modules

To add new hardware modules (sensors, servos, etc.):

1. **Create a new ROS 2 package** under `src/` (e.g., `tank_sensors`)
2. **Add pin definitions** to `src/config/pins.yaml`
3. **Create message types** for inter-module communication
4. **Update tank_main** to integrate the new module
5. **Add launch configuration** in `tank_main/launch/`

Example extension for sensor integration:

```yaml
# In src/config/pins.yaml
tank_sensor_node:
  ros__parameters:
    # Sensor pin definitions
    distance_sensor_pin: 24
    voltage_sensor_pin: 25
```

## Dependencies

- **rclcpp**: ROS 2 C++ client library
- **tank_msgs**: Shared ROS command messages
- **tank_gpio**: GPIO/L298N motor controller
- **tank_rc_receiver**: ELRS Crossfire UART input
- **tank_logger**: Custom logging utility
- **lgpio**: GPIO and PWM control library (optional, enables real hardware control)

## Notes

- With the default CMake setting `TANK_CONTROL_GPIO=AUTO`, missing lgpio headers or library produce a simulation-only build and a warning.
- With hardware support enabled, a chip/permission/claim failure stops startup with a nonzero exit code. It does not silently switch to simulation.
- Set `simulation_mode: true` to run on a development machine even when lgpio is installed.
- GPIO access is local through `/dev/gpiochipN`; no GPIO daemon is required.
- Central config can be extended without modifying individual package configs
- Each module is independently launchable for development/testing
- Messages flow through ROS topics for loose coupling between modules

## GPIO configuration and migration

`gpio_chip` is the device index in `/dev/gpiochipN`. Verify the device that owns
the header GPIO on the target OS, for example with `gpiodetect` from `gpiod`.
The index is not guaranteed by the Raspberry Pi model. Motor pin parameters are
line offsets on that device; the supplied Raspberry Pi 4 configuration uses BCM
numbers, not physical header pin numbers. All six offsets must be distinct.

`pwm_frequency_hz` accepts integer frequencies from 1 to 10000 Hz. lgpio generates
software-timed PWM with duty cycles in percent. `max_pwm` remains a positive
quantization resolution for compatibility with the previous configuration:
`duty_percent = 100 * round(abs(speed) * max_pwm) / max_pwm`. It does not limit
maximum speed; a normalized magnitude of 1 still produces 100% duty.

Both enable lines are claimed low before the direction lines. A direction change
cancels active PWM, forces enable low, clears the direction lines, then applies the
new direction and PWM. A zero command disables enable and both direction lines.
Invalid (NaN/infinite) commands request a stop. GPIO failures during commands
request a stop of both motors and terminate the node with a nonzero exit code.
Cleanup also runs after partial startup failures and attempts every stop operation,
reporting errors instead of throwing from the destructor.

Commands remain active until the next command or normal node shutdown; this change
does not add a command timeout. Hardware operation still needs validation on the
actual board, including PWM timing and direction changes under load.

API reference: [lgpio C API](https://lg.raspberrybasic.org/lgpio.html#lgTxPwm).

## CMake layout

Packages use CMake 3.16 or newer and target-scoped C++17 requirements, includes,
compiler warnings and link dependencies. ROS dependencies may require a newer
language standard transitively. Only `tank_msgs` enables C as well as C++ for
ROS interface generation; `tank_config` has no compiled language and `tank_gpio`
only compiles C++.

`tank_interfaces/tank_gpio/cmake/FindLGPIO.cmake` exposes `lgpio::lgpio` only when both
`lgpio.h` and the library are found. Backend selection is controlled by:

| CMake setting | Result |
| --- | --- |
| `TANK_CONTROL_GPIO=AUTO` | Hardware support when lgpio development files are found; otherwise simulation |
| `TANK_CONTROL_GPIO=ON` | Require lgpio; configuration fails if it is missing |
| `TANK_CONTROL_GPIO=OFF` | Simulation-only build, regardless of installed libraries |

Pass the selection with `colcon build --cmake-args -DTANK_CONTROL_GPIO=ON` on the
hardware, or use `OFF` for an explicit simulation build. No platform-name guessing
is used. Runtime `simulation_mode: true` also disables GPIO in a hardware build.

Message consumers link the `tank_msgs` C++ typesupport target explicitly. `tank_logger`
exports its CMake target and thread dependency, with headers under a package-specific
install include directory. Node implementation headers stay private; ROS message
headers are installed by rosidl. Package manifests include launch dependencies.

## Useful options

To run the orchestrator demo separately with temporary parameters:

```bash
ros2 run tank_main tank_main_node --ros-args \
  -p demo_mode_enabled:=true \
  -p demo_phase_duration_seconds:=3
```
