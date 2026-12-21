# `piper_mit_control`

ros2\_controlのhardware interfaceとして、`agx_arm_ctrl`向けの`agx_arm_msgs/msg/MoveMITMsg`型
トピックを送り出す仕組み。ros2\_controlのControllerは`joint_trajectory_controller`を使用する。

The programs in this repository **use another type** of `agx_arm_msgs/msg/MoveMITMsg` message, which is different from the one used in original `agx_arm_ctrl`. The difference is that the `header` field is added to the message, for the purpose of recording the timestamp of the message.

Please refer to the [MoveMITMsg.msg file in the `agx_arm_ros`(`ros2_ucl2` branch) repository](https://github.com/TSUSAKA-ucl/agx_arm_ros/blob/ros2_ucl2/src/agx_arm_msgs/msg/MoveMITMsg.msg) for the definition of the message.

# Build
1. clone this repository into your ROS2 workspace
   ```
   cd <your_ros2_ws>/src
   git clone https://github.com/TSUSAKA-ucl/piper_mit_control.git
   ```
2. clone dependent repositories into your ROS2 workspace
   ```
   cd <your_ros2_ws>/src
   git clone https://github.com/TSUSAKA-ucl/agx_arm_ros.git
   git clone https://github.com/TSUSAKA-ucl/mqtt_teleop.git
   ```
3. build the workspace
   ```
   cd <your_ros2_ws>
   colcon build --symlink-install
   ```
4. source the workspace
   ```
   source <your_ros2_ws>/install/setup.bash
   ```

# Demo
1. enable piper and go to zero position
   ```
   ros2 run mqtt_teleop piper_v2_cmd.py -r reset
   ros2 run mqtt_teleop piper_v2_cmd.py -r enable
   ros2 run mqtt_teleop piper_v2_cmd.py -r go_zero
   ```
   See [`mqtt_teleop` repository](https://github.com/TSUSAKA-ucl/mqtt_teleop.git)  
   You may have to use `--can_port` option to specify the CAN port name.
2. launch `agx_arm_ctrl_single_node`
   ```
   ros2 launch mqtt_teleop start_single_agx_arm.launch.py can_port:=can0 status_rate:=200.0
   ```
   `can0` must be replaced with the actual CAN port name.
3. launch `ros2_control_node` for Piper hardware interface
   ```
   ros2 launch piper_bringup piper_reset_control.launch.py
   ```
4. activate `joint_trajectory_controller`
   ```
   ros2 control switch_controllers --start-controllers joint_trajectory_controller
   ```
5. do demo
   ```
   ros2 run piper_bringup send_goal_with_start_marker.py samples/move_j5_test_traj.yaml
   ```
   In `move_j5_test_traj.yaml`, wide range of joint angles are defined.
   Please **BE CAREFUL** not to hit the obstacles in the environment.
6. deactivate `joint_trajectory_controller`
   ```
   ros2 control switch_controllers --stop-controllers joint_trajectory_controller
   ```

# ToDo
`mqtt_teleop`ノードに対応するため、hardware interfaceと`mqtt_teleop`ノードには以下の機能追加がされる予定
0. `mqtt_teleop`ノードはros2\_controlを経由せずに直接`agx_arm_ctrl`と話すことができるので、ros2
   controlのhardware interfaceに何もpublishしないモードを設ける
1. FSMを設計し直し、MQTTの`control/[q1-id]{"joints":...}`だけでなく、モードチェンジのを定義する
2. テレオペ時のコンプライアンス制御を実現するため、現在`mqtt_teleop`ノードを`agx_arm_ctrl`の
   `/control/move_js`トピックを出力しているが`/control/move_mit`にも対応させる
3. 
