GPIO local mediante lgpio; no requiere daemon.
Instalar dependencias GPIO (Ubuntu 24.04 / 26.04):
sudo apt install -y liblgpio-dev
sudo usermod -a -G gpio $USER
Volver a iniciar sesión para aplicar el grupo. Verificar permisos de /dev/gpiochipN.
Ajustar gpio_chip al dispositivo de la placa; no asumir el índice por modelo.
Para simular: simulation_mode: true en tank_config/config/pins.yaml.
Detalles de CMake y GPIO: ARCHITECTURE.md.

Msg de tirar
ros2 topic pub --once /tank/cmd tank_control/msg/TankCommand "{speed: 1.0, turn: 0.0}"

Msg de parar
ros2 topic pub --once /tank/cmd tank_control/msg/TankCommand "{speed: 0.0, turn: 0.0}"
