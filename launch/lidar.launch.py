from ament_index_python.packages import get_package_share_directory
from launch import LaunchDescription
from launch.actions import DeclareLaunchArgument
from launch.substitutions import LaunchConfiguration
from launch_ros.actions import Node
import os


def generate_launch_description():
    share_dir = get_package_share_directory('ydlidar')
    params_file = LaunchConfiguration('params_file')

    return LaunchDescription([
        DeclareLaunchArgument(
            'params_file',
            default_value=os.path.join(share_dir, 'config', 'ydlidar.yaml'),
            description='Path to the ROS2 parameters file.'
        ),
        Node(
            package='ydlidar',
            executable='ydlidar_node',
            name='ydlidar_node',
            output='screen',
            emulate_tty=True,
            parameters=[params_file],
        ),
        Node(
            package='tf2_ros',
            executable='static_transform_publisher',
            name='base_link_to_laser',
            arguments=['0.2245', '0.0', '0.2', '0', '0', '0', 'base_footprint', 'laser_frame'],
        ),
    ])
