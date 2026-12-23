from launch import LaunchDescription
from launch.actions import DeclareLaunchArgument, IncludeLaunchDescription
from launch.launch_description_sources import PythonLaunchDescriptionSource
from launch.substitutions import LaunchConfiguration, PathJoinSubstitution
from launch_ros.substitutions import FindPackageShare


def generate_launch_description():
    # 統合launchファイル側で受け取る引数（デフォルト値を運用に合わせて設定）
    can_port_arg = DeclareLaunchArgument(
        'can_port',
        default_value='can0',
        description='CAN port to be used by the AGX Arm node.'
    )

    status_rate_arg = DeclareLaunchArgument(
        'status_rate',
        default_value='200.0',
        description='Publishing rate in Hz for diagnostic status topics.'
    )

    arm_type_arg = DeclareLaunchArgument(
        'arm_type',
        default_value='piper',
        description='Robotic arm type (e.g. nero, piper, piper_h, piper_l, piper_x).'
    )

    namespace_arg = DeclareLaunchArgument(
        'namespace',
        default_value='',
        description='ROS namespace for this arm instance.'
    )

    log_level_arg = DeclareLaunchArgument(
        'log_level',
        default_value='info',
        description='Logging level (debug, info, warn, error, fatal).'
    )

    # 1. AGX Arm ドライバノードのlaunchをインクルード
    agx_arm_launch = IncludeLaunchDescription(
        PythonLaunchDescriptionSource([
            PathJoinSubstitution([
                FindPackageShare('mqtt_teleop'),
                'launch',
                'start_single_agx_arm.launch.py'
            ])
        ]),
        launch_arguments={
            'can_port': LaunchConfiguration('can_port'),
            'status_rate': LaunchConfiguration('status_rate'),
            'arm_type': LaunchConfiguration('arm_type'),
            'namespace': LaunchConfiguration('namespace'),
            'log_level': LaunchConfiguration('log_level'),
        }.items()
    )

    # 2. ros2_control / joint_trajectory_controller のlaunchをインクルード
    reset_control_launch = IncludeLaunchDescription(
        PythonLaunchDescriptionSource([
            PathJoinSubstitution([
                FindPackageShare('piper_bringup'),
                'launch',
                'piper_reset_control.launch.py'
            ])
        ])
    )

    return LaunchDescription([
        can_port_arg,
        status_rate_arg,
        arm_type_arg,
        namespace_arg,
        log_level_arg,
        agx_arm_launch,
        reset_control_launch,
    ])
