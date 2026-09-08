from launch import LaunchDescription
from launch_ros.actions import Node
from launch.actions import DeclareLaunchArgument
from launch.conditions import LaunchConfigurationEquals
from launch.substitutions import LaunchConfiguration
from ament_index_python.packages import get_package_share_directory
import os


def generate_launch_description():
    # Get the config from tank_config package (installed)
    tank_config_share = get_package_share_directory('tank_config')
    config_file = os.path.join(tank_config_share, 'config', 'pins.yaml')
    
    if not os.path.exists(config_file):
        raise FileNotFoundError(
            f"Config file not found at: {config_file}\n"
        )
    
    # Declare launch argument for RC receiver
    use_rc_receiver = DeclareLaunchArgument(
        'use_rc_receiver',
        default_value='true',
        description='Enable RC receiver (ELRS Crossfire)'
    )
    
    # TankController node - listens for commands on /tank/cmd
    tank_controller_node = Node(
        package="tank_control",
        executable="tank_controller_node",
        name="tank_controller_node",
        parameters=[config_file],
        output="screen",
    )

    # Tank Orchestrator node - sends commands to /tank/cmd
    tank_orchestrator_node = Node(
        package="tank_main",
        executable="tank_main_node",
        name="tank_orchestrator_node",
        parameters=[config_file],
        output="screen",
    )

    # RC Receiver node - reads from Crossfire and sends commands to /tank/cmd
    rc_receiver_node = Node(
        package="tank_rc_receiver",
        executable="tank_rc_receiver_node",
        name="tank_rc_receiver_node",
        parameters=[config_file],
        output="screen",
        condition=LaunchConfigurationEquals('use_rc_receiver', 'true'),
    )

    return LaunchDescription([
        use_rc_receiver,
        tank_controller_node,
        tank_orchestrator_node,
        rc_receiver_node,
    ])
