turn on pigiod
sudo pigpiod
Instalar dependencias GPIO (Ubuntu 24.04 / 26.04):
sudo apt install -y liblgpio-dev
sudo usermod -a -G gpio $USER

Msg de tirar
ros2 topic pub --once /tank/cmd tank_control/msg/TankCommand "{speed: 1.0, turn: 0.0}"

Msg de parar
ros2 topic pub --once /tank/cmd tank_control/msg/TankCommand "{speed: 0.0, turn: 0.0}"