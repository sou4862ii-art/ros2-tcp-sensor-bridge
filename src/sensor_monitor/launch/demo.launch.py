"""全体を 1 回で起動する

  ros2 launch sensor_monitor demo.launch.py
  ros2 launch sensor_monitor demo.launch.py use_turtlesim:=false   # 画面なしで動かす
  ros2 launch sensor_monitor demo.launch.py drop_every:=15         # 15 秒ごとに切断させる
"""
import os

from ament_index_python.packages import get_package_share_directory
from launch import LaunchDescription
from launch.actions import DeclareLaunchArgument
from launch.conditions import IfCondition
from launch.substitutions import LaunchConfiguration
from launch_ros.actions import Node


def generate_launch_description():
    params = os.path.join(get_package_share_directory('sensor_monitor'), 'config', 'params.yaml')
    use_turtlesim = LaunchConfiguration('use_turtlesim')

    return LaunchDescription([
        DeclareLaunchArgument('use_turtlesim', default_value='true',
                              description='turtlesim の画面を出すか'),
        DeclareLaunchArgument('spike_every', default_value='20.0',
                              description='疑似装置が高い値を出す間隔 [秒]'),
        DeclareLaunchArgument('garbage_every', default_value='7.0',
                              description='疑似装置が崩れた行を送る間隔 [秒]'),
        DeclareLaunchArgument('drop_every', default_value='0.0',
                              description='疑似装置が接続を切る間隔 [秒]（0 で切らない）'),

        Node(package='turtlesim', executable='turtlesim_node', name='turtlesim',
             condition=IfCondition(use_turtlesim)),
        Node(package='fake_tcp_device', executable='fake_device', name='fake_device',
             output='screen',
             arguments=['--port', '5000',
                        '--spike-every', LaunchConfiguration('spike_every'),
                        '--garbage-every', LaunchConfiguration('garbage_every'),
                        '--drop-every', LaunchConfiguration('drop_every')]),
        Node(package='tcp_sensor_bridge', executable='bridge_node', name='tcp_sensor_bridge',
             output='screen', parameters=[params]),
        Node(package='sensor_filter', executable='moving_average_node', name='moving_average',
             output='screen', parameters=[params]),
        Node(package='sensor_monitor', executable='monitor_node', name='sensor_monitor',
             output='screen', parameters=[params]),
    ])
