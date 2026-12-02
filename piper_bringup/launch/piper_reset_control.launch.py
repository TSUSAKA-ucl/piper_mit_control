from launch import LaunchDescription
from launch.substitutions import Command, FindExecutable, PathJoinSubstitution
from launch_ros.actions import Node
from launch_ros.substitutions import FindPackageShare


def generate_launch_description():
    urdf_file = PathJoinSubstitution(
        [FindPackageShare("piper_bringup"), "urdf", "piper_dummy.urdf.xacro"]
    )
    controllers_file = PathJoinSubstitution(
        [FindPackageShare("piper_bringup"), "config", "controllers.yaml"]
    )

    robot_description = {
        "robot_description": Command([FindExecutable(name="xacro"), " ", urdf_file])
    }

    robot_state_publisher_node = Node(
        package="robot_state_publisher",
        executable="robot_state_publisher",
        output="screen",
        parameters=[robot_description],
    )

    ros2_control_node = Node(
        package="controller_manager",
        executable="ros2_control_node",
        output="screen",
        parameters=[robot_description, controllers_file],
    )

    # 起動時は inactive 状態で待機させる
    jtc_spawner = Node(
        package="controller_manager",
        executable="spawner",
        arguments=[
            "joint_trajectory_controller",
            "--inactive",
            "-c",
            "/controller_manager",
        ],
        output="screen",
    )

    return LaunchDescription(
        [
            robot_state_publisher_node,
            ros2_control_node,
            jtc_spawner,
        ]
    )
