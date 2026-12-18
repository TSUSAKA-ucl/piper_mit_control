#!/usr/bin/env python3
import sys
import yaml
import rclpy
from rclpy.node import Node
from rclpy.action import ActionClient
from rosidl_runtime_py.set_message import set_message_fields
from control_msgs.action import FollowJointTrajectory
from std_msgs.msg import Header


class TrajectorySenderWithMarker(Node):
    def __init__(self, yaml_path: str):
        super().__init__('trajectory_sender_with_marker')
        self.yaml_path = yaml_path
        
        # 目印用トピックのPublisher
        self.marker_pub = self.create_publisher(Header, '/trajectory_start_marker', 10)
        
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

        self.get_logger().info('Goalを送信します...')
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
        marker.frame_id = self.yaml_path  # どのYAMLを実行したかメモを残せる
        self.marker_pub.publish(marker)

        self.get_logger().info(f'Goal受理 & 目印Publish完了 (stamp: {marker.stamp.sec}.{marker.stamp.nanosec:09d})')

        # 完了まで待機
        self.result_future = goal_handle.get_result_async()
        self.result_future.add_done_callback(self.get_result_callback)

    def get_result_callback(self, future):
        result = future.result().result
        self.get_logger().info(f'軌道実行完了 (error_code: {result.error_code})')
        rclpy.shutdown()


def main():
    if len(sys.argv) < 2:
        print('使い方: python3 send_traj_with_marker.py test_traj.yaml')
        sys.exit(1)

    rclpy.init()
    node = TrajectorySenderWithMarker(sys.argv[1])
    node.send_goal()
    rclpy.spin(node)


if __name__ == '__main__':
    main()
