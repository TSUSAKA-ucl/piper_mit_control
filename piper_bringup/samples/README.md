# (ros2 controlの)`joint_trajectory_controller`のactionを直接使うサンプル

0. PiPER power on
   ```
   ros2 run mqtt_teleop piper_v2_cmd.py -r reset
   ros2 run mqtt_teleop piper_v2_cmd.py -r enable_gripper
   ```
   テスト: `piper_sdk`はreset/enable失敗すことがあるため
   ```
   ros2 run mqtt_teleop piper_v2_cmd.py -r go_zero_move_gripper
   ```
1. launch `agx_arm_ctrl`
   ```
   ros2 launch mqtt_teleop start_single_agx_arm.launch.py can_port:=can_piper_r4e31 status_rate:=200.0
   ```
2. launch `ros2_control_node`
   ```
   ros2 launch piper_bringup piper_reset_control.launch.py
   ```
3. activate `joint_trajectory_controller`
   MQTT(MetaworkMQTT)からの目標値送信を止めたら`joint_trajectory_controller`をactiveにする
   ```
   ros2 control switch_controllers --activate joint_trajectory_controller
   ```
4. 動作
   `joint_trajectory_controller`のaction serverで動かす
   ```
   ros2 action send_goal /joint_trajectory_controller/follow_joint_trajectory \
	   control_msgs/action/FollowJointTrajectory \
	   "`cat move_j4_test.yaml`"
   ```
   or
   ```
   #!/usr/bin/bash
   ros2 action send_goal /joint_trajectory_controller/follow_joint_trajectory \
	   control_msgs/action/FollowJointTrajectory \
	   "$(< move_j4_test.yaml)"
   ```
5. deactivate
   ```
   ros2 control switch_controllers --deactivate joint_trajectory_controller

   ```
   再度MetaworkMQTTからの目標値で動かすことができる
