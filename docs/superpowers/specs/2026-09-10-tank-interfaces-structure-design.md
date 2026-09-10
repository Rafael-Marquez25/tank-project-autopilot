# Tank interfaces package restructuring

## Goal

Replace the ROS 2 package `tank_control` with `tank_interfaces` and group its
existing GPIO controller implementation under an internal `gpio_interfaces`
source/include directory. The change is structural only: runtime behavior,
topics, parameters, executable names, node names, and GPIO logic remain
unchanged.

## Resulting layout

```text
tank_interfaces/
├── CMakeLists.txt
├── package.xml
├── cmake/FindLGPIO.cmake
├── config/pins.yaml
├── launch/tank_controller.launch.py
├── msg/TankCommand.msg
├── include/tank_interfaces/gpio_interfaces/tank_controller.hpp
└── src/gpio_interfaces/
    ├── tank_controller.cpp
    └── tank_controller_node.cpp
```

`tank_interfaces` is the only ROS package in this tree. `gpio_interfaces` is an
internal grouping directory, not a nested ROS package, so normal `colcon`
package discovery continues to work.

## Package and API reference changes

- Rename the package directory, CMake project, and package manifest from
  `tank_control` to `tank_interfaces`.
- Move the existing controller header and sources into the layout above.
- Change the controller include path to
  `tank_interfaces/gpio_interfaces/tank_controller.hpp`.
- Change generated message references from
  `tank_control::msg::TankCommand` and
  `tank_control/msg/tank_command.hpp` to their `tank_interfaces` equivalents.
- Update dependencies and generated typesupport targets in `tank_main` and
  `tank_rc_receiver`.
- Update launch package references and user documentation.

These are intentional source-level breaking changes caused by the ROS package
rename. No compatibility alias package will be added because the requested
scope is a clean structural rename.

## Preserved behavior

The following identifiers and behavior stay unchanged:

- Executable: `tank_controller_node`
- Node name: `tank_controller_node`
- Command topic: `/tank/cmd`
- Message fields and semantics
- Configuration keys and file contents
- `TankController` class behavior
- GPIO/lgpio discovery and simulation fallback behavior

## Existing local changes

The current working tree contains user modifications in the controller header,
controller implementation, central pin configuration, receiver CMake file, and
architecture documentation. Renames and reference updates must preserve those
changes and must not revert or overwrite unrelated edits.

## Verification

After restructuring:

1. Search the source tree for stale `tank_control` paths, dependency names,
   namespaces, and launch package references.
2. Run a targeted `colcon build` for `tank_interfaces`, `tank_rc_receiver`, and
   `tank_main` from the workspace root.
3. Report any hardware-only validation that cannot be performed locally; no
   physical GPIO execution is required for this structural change.
