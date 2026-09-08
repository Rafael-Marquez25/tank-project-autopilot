# Tank Control System - Project Structure

## Components

### 1. **tank_main** - Main Orchestrator

**Purpose**: Central entry point that orchestrates all tank subsystems.

**Responsibilities**:

- Publishes high-level commands to the tank control system via ROS messages

**Publishing Topics**:

- `/tank/cmd` - Sends `TankCommand` messages to control the tank

**Demo Mode**:

- Enable with `demo_mode: true` parameter
- Automatically sends test commands (forward, turn, reverse, stop)

### 2. **tank_control** - Motor Controller

**Purpose**: Low-level motor control for the tank.

**Subscribes To**:

- `/tank/cmd` - Receives `TankCommand` messages (speed, turn)

**Dependencies**:

- Reads hardware pin configuration from central config, if not defined, uses default config
- Uses pigpiod for GPIO control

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
cd ~/tank_project
colcon build
```

### Source the workspace:

```bash
source install/setup.bash
```

### Run pigpiod:

```bash
sudo pigpiod
```

### Run the complete system:

```bash
ros2 launch tank_main tank_system.launch.py
```

### Run tank_control standalone (with fallback to central config):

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
- **pigpiod_if2**: GPIO control library (optional, enables real hardware control)

## Notes

- The system runs in **simulation mode** if `pigpiod_if2` is not available (Dont run pigpiod)
- Central config can be extended without modifying individual package configs
- Each module is independently launchable for development/testing
- Messages flow through ROS topics for loose coupling between modules

## Usefull options

If you want to change a parameter only for testing, you could use 

```bash
ros2 launch tank_main tank_system.launch.py --ros-args \
  -p tank_orchestrator_node.demo_mode_enabled:=true \
  -p tank_orchestrator_node.demo_phase_duration_seconds:=3
```