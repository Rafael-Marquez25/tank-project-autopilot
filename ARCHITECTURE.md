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

### 2. **tank_control** - Motor Controller

**Purpose**: Low-level motor control for the tank.

**Subscribes To**:

- `/tank/cmd` - Receives `TankCommand` messages (speed, turn)

**Dependencies**:

- Launch files load hardware pin configuration from `tank_config/config/pins.yaml`.
- `tank_control/config/pins.yaml` is a standalone copy for direct `ros2 run` usage.
- Uses lgpio for GPIO and PWM control (via Linux /dev/gpiochip)

## Communication Flow

```
User/Controller
    |
    v
tank_main (TankOrchestrator)
    |
    | Publishes /tank/cmd
    | (TankCommand: speed, turn)
    v
tank_control (TankController)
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

### Run the complete system:

```bash
ros2 launch tank_main tank_system.launch.py
```

### Run tank_control standalone (using central config):

```bash
ros2 launch tank_control tank_controller.launch.py
```

### Publish manual commands:

```bash
ros2 topic pub --once /tank/cmd tank_control/msg/TankCommand "{speed: 1.0, turn: 0.0}"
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
language standard transitively. Only `tank_control` enables C as well as C++ for
ROS interface generation; `tank_config` has no compiled language.

`tank_control/cmake/FindLGPIO.cmake` exposes `lgpio::lgpio` only when both
`lgpio.h` and the library are found. Backend selection is controlled by:

| CMake setting | Result |
| --- | --- |
| `TANK_CONTROL_GPIO=AUTO` | Hardware support when lgpio development files are found; otherwise simulation |
| `TANK_CONTROL_GPIO=ON` | Require lgpio; configuration fails if it is missing |
| `TANK_CONTROL_GPIO=OFF` | Simulation-only build, regardless of installed libraries |

Pass the selection with `colcon build --cmake-args -DTANK_CONTROL_GPIO=ON` on the
hardware, or use `OFF` for an explicit simulation build. No platform-name guessing
is used. Runtime `simulation_mode: true` also disables GPIO in a hardware build.

Message consumers link the C++ typesupport target explicitly. `tank_logger`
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
