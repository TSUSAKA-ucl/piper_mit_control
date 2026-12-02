# `piper_mit_control`

ros2\_controlのhardware interfaceとして、`agx_arm_ctrl`向けの`agx_arm_msgs/msg/MoveMITMsg`型
トピックを送り出す仕組み。ros2\_controlのControllerは`joint_trajectory_controller`を使用する。

`mqtt_teleop`ノードに対応するため、hardware interfaceと`mqtt_teleop`ノードには以下の機能追加がされる予定
0. `mqtt_teleop`ノードはros2\_controlを経由せずに直接`agx_arm_ctrl`と話すことができるので、ros2
   controlのhardware interfaceに何もpublishしないモードを設ける
1. FSMを設計し直し、MQTTの`control/[q1-id]{"joints":...}`だけでなく、モードチェンジのを定義する
2. テレオペ時のコンプライアンス制御を実現するため、現在`mqtt_teleop`ノードを`agx_arm_ctrl`の
   `/control/move_js`トピックを出力しているが`/control/move_mit`にも対応させる
3. 

