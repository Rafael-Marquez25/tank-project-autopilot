# Split ROS messages and GPIO control packages

## Goal

Convert `tank_interfaces` from a ROS 2 package into an organizational directory
containing two focused packages:

- `tank_msgs`, which owns the ROS messages shared by the system.
- `tank_gpio`, which owns the Raspberry Pi GPIO/L298N controller.

The split changes package names and source-level message namespaces, but preserves
runtime behavior, topic names, message fields, node names, executable names,
parameters, GPIO behavior, and simulation fallback behavior.

## Resulting layout

```text
tank_interfaces/                         # Organizational directory only
├── tank_msgs/                           # ROS 2 interface package
│   ├── CMakeLists.txt
│   ├── package.xml
│   └── msg/TankCommand.msg
└── tank_gpio/                           # ROS 2 hardware package
    ├── CMakeLists.txt
    ├── package.xml
    ├── cmake/FindLGPIO.cmake
    ├── config/pins.yaml
    ├── launch/tank_controller.launch.py
    ├── include/tank_gpio/tank_controller.hpp
    └── src/
        ├── tank_controller.cpp
        └── tank_controller_node.cpp
```

The parent `tank_interfaces` directory will not contain `package.xml` or a
top-level `CMakeLists.txt`. `colcon` will discover both nested packages
recursively.

## Package responsibilities

### `tank_msgs`

`tank_msgs` contains `TankCommand.msg` and the minimum dependencies required for
ROS interface generation. It has no dependency on GPIO, `rclcpp`, configuration,
launch, or `tank_logger`.

Generated C++ code moves from:

```cpp
#include "tank_interfaces/msg/tank_command.hpp"
tank_interfaces::msg::TankCommand
```

to:

```cpp
#include "tank_msgs/msg/tank_command.hpp"
tank_msgs::msg::TankCommand
```

### `tank_gpio`

`tank_gpio` contains the controller node, its private implementation header,
GPIO discovery module, launch file, and local configuration copy. It depends on
`rclcpp`, `tank_msgs`, and `tank_logger`, with the existing runtime dependencies
for launch and central configuration.

The controller header moves from
`tank_interfaces/gpio_interfaces/tank_controller.hpp` to
`tank_gpio/tank_controller.hpp`. The implementation remains private to the
`tank_controller_node` executable and is not exported as a reusable library.

The following runtime identifiers remain unchanged:

- Executable: `tank_controller_node`
- Node name: `tank_controller_node`
- Command topic: `/tank/cmd`
- Message fields: `speed` and `turn`
- Launch file: `tank_controller.launch.py`
- CMake GPIO selector: `TANK_CONTROL_GPIO=AUTO|ON|OFF`

Launch commands change from `ros2 launch tank_interfaces ...` to
`ros2 launch tank_gpio ...`.

## Dependency migration

- `tank_main` replaces its build dependency on `tank_interfaces` with
  `tank_msgs`, uses the new generated-message namespace, and declares a runtime
  dependency on `tank_gpio` because its system launch file starts that package.
- `tank_rc_receiver` replaces its dependency on `tank_interfaces` with
  `tank_msgs` and uses the new generated-message namespace.
- `tank_gpio` depends on `tank_msgs` to subscribe to `TankCommand` and on
  `tank_logger` for logging.
- No compatibility package or namespace alias named `tank_interfaces` will be
  retained. All in-repository consumers and documentation will migrate together.

The resulting dependency direction is:

```text
tank_main ---------> tank_msgs <--------- tank_rc_receiver
    |                    ^
    | runtime            |
    v                    |
tank_gpio ---------------+
    |
    +--------------------> tank_logger
```

## Error handling and hardware behavior

The split must not change controller behavior. Missing `lgpio` development files
continue to produce a simulation-only build in `AUTO` mode, `ON` continues to
require hardware support, and `OFF` continues to disable it. Runtime GPIO
initialization, command validation, stopping behavior, cleanup, and error logging
remain unchanged.

The existing launch files continue to fail clearly when the central
`tank_config/config/pins.yaml` installation cannot be found.

## Documentation migration

Update architecture and usage documentation so that:

- Message types use `tank_msgs/msg/TankCommand`.
- GPIO launch commands use `tank_gpio`.
- The component list distinguishes the message contract from the hardware
  implementation.
- CMake notes assign C interface generation to `tank_msgs` and GPIO discovery to
  `tank_gpio`.

## Existing local changes

The working tree contains an in-progress migration from `tank_control` to the
current `tank_interfaces` package, local GPIO/configuration changes, and the
approved relocation of `tank_logger`. The implementation must preserve all of
those changes, treat the current working files as the source of truth, and avoid
reverting unrelated edits.

## Verification

1. Confirm `colcon list` discovers `tank_msgs` and `tank_gpio` at their nested
   paths and no longer discovers a package named `tank_interfaces`.
2. Search source, manifests, launch files, and documentation for stale
   `tank_interfaces` package and C++ namespace references.
3. Build `tank_msgs`, `tank_gpio`, `tank_rc_receiver`, and `tank_main`, including
   their dependencies, in an isolated build directory.
4. Run package tests if any are registered.
5. Confirm the installed message is addressable as
   `tank_msgs/msg/TankCommand` and the installed controller executable belongs to
   `tank_gpio`.
6. Report that physical GPIO behavior still requires validation on the target
   Raspberry Pi; no live hardware operation is part of this structural change.

## Rejected alternative

Keeping `TankCommand.msg` inside `tank_gpio` would require publishers such as
`tank_main` and `tank_rc_receiver` to depend on a hardware-specific package only
to obtain the shared command contract. A separate `tank_msgs` package keeps the
message reusable and the dependency graph one-directional.
