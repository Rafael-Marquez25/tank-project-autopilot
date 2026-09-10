from launch import LaunchDescription
from launch_ros.actions import Node
from ament_index_python.packages import get_package_share_directory
import os


def generate_launch_description():
    # Get the config from tank_config package
    tank_config_share = get_package_share_directory('tank_config')
    config_file = os.path.join(tank_config_share, 'config', 'pins.yaml')
    
    if not os.path.exists(config_file):
        raise FileNotFoundError(f"Config file not found at: {config_file}")

    return LaunchDescription([
        Node(
            package='tank_rc_receiver',
            executable='tank_rc_receiver_node',
            name='tank_rc_receiver_node',
            output='screen',
            parameters=[config_file],
        )
    ])
