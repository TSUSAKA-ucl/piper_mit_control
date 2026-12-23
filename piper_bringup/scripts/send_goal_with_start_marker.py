#!/usr/bin/env python3
import os
import sys
import yaml
import rclpy
from rclpy.node import Node
from rclpy.action import ActionClient
from rclpy.utilities import remove_ros_args
from rosidl_runtime_py.set_message import set_message_fields
from control_msgs.action import FollowJointTrajectory
from std_msgs.msg import Header
from ros2_path_utils import detect_package_name, resolve_file_path


class TrajectorySenderWithMarker(Node):
    def __init__(self, yaml_path: str):
        super().__init__('trajectory_sender_with_marker')
        self.yaml_path = yaml_path

        # 単発のトピックをbag recordが取り落とさないように
        # Transient Local, Reliableにする
        qos_profile = rclpy.qos.QoSProfile(
            depth=10,
            durability=rclpy.qos.DurabilityPolicy.TRANSIENT_LOCAL,
            reliability=rclpy.qos.ReliabilityPolicy.RELIABLE
            )
        # 目印用トピックのPublisher
        self.marker_pub = self.create_publisher(Header,
                                                '/trajectory_start_marker',
                                                qos_profile)
        # Action Client
        self.action_client = ActionClient(
            self,
            FollowJointTrajectory,
            '/joint_trajectory_controller/follow_joint_trajectory'
        )

    def send_goal(self):
        self.get_logger().info('Actionサーバーを待機中...')
        self.action_client.wait_for_server()

        # YAMLファイルを読み込んでGoalメッセージに変換
        with open(self.yaml_path, 'r') as f:
            yaml_data = yaml.safe_load(f)

        goal_msg = FollowJointTrajectory.Goal()
        set_message_fields(goal_msg, yaml_data)

        self.get_logger().info(f'Goalを送信します... ({self.yaml_path})')
        self.send_goal_future = self.action_client.send_goal_async(goal_msg)
        self.send_goal_future.add_done_callback(self.goal_response_callback)

    def goal_response_callback(self, future):
        goal_handle = future.result()
        if not goal_handle.accepted:
            self.get_logger().error('Goalが拒否されました')
            rclpy.shutdown()
            return

        # ゴールが受理された（＝補間・動作開始の基準）瞬間に目印をPublish
        marker = Header()
        marker.stamp = self.get_clock().now().to_msg()
        marker.frame_id = self.yaml_path
        self.marker_pub.publish(marker)

        self.get_logger().info(
            f'Goal受理 & 目印Publish完了 (stamp: {marker.stamp.sec}.{marker.stamp.nanosec:09d})'
        )

        # 完了まで待機
        self.result_future = goal_handle.get_result_async()
        self.result_future.add_done_callback(self.get_result_callback)

    def get_result_callback(self, future):
        result = future.result().result
        self.get_logger().info(f'軌道実行完了 (error_code: {result.error_code})')
        rclpy.shutdown()


def main():
    package_name = detect_package_name(__file__)
    args = remove_ros_args(sys.argv)

    if len(args) < 2:
        print(f'使い方: ros2 run {package_name} {os.path.basename(__file__)} <YAMLパス>')
        print('  例1 (share基準): data/test_traj.yaml')
        print('  例2 (相対パス) : ./test_traj.yaml')
        print('  例3 (フルパス) : /home/user/test_traj.yaml')
        sys.exit(1)

    try:
        resolved_path = resolve_file_path(args[1], package_name=package_name)
    except FileNotFoundError as e:
        print(f'エラー: {e}', file=sys.stderr)
        sys.exit(1)

    rclpy.init()
    node = TrajectorySenderWithMarker(resolved_path)
    node.send_goal()
    rclpy.spin(node)


if __name__ == '__main__':
    main()
