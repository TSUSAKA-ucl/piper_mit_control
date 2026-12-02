#ifndef PIPER_HARDWARE_INTERFACE__PIPER_MIT_SYSTEM_HPP_
#define PIPER_HARDWARE_INTERFACE__PIPER_MIT_SYSTEM_HPP_

#include <memory>
#include <mutex>
#include <string>
#include <vector>

#include "agx_arm_msgs/msg/move_mit_msg.hpp"
#include "hardware_interface/handle.hpp"
#include "hardware_interface/hardware_info.hpp"
#include "hardware_interface/system_interface.hpp"
#include "hardware_interface/types/hardware_interface_return_values.hpp"
#include "rclcpp/rclcpp.hpp"
#include "rclcpp_lifecycle/state.hpp"
#include "sensor_msgs/msg/joint_state.hpp"

namespace piper_hardware_interface
{

class PiperMitSystem : public hardware_interface::SystemInterface
{
public:
  hardware_interface::CallbackReturn on_init(
    const hardware_interface::HardwareInfo & info) override;

  std::vector<hardware_interface::StateInterface> export_state_interfaces() override;
  std::vector<hardware_interface::CommandInterface> export_command_interfaces() override;

  hardware_interface::CallbackReturn on_activate(
    const rclcpp_lifecycle::State & previous_state) override;

  hardware_interface::CallbackReturn on_deactivate(
    const rclcpp_lifecycle::State & previous_state) override;

  hardware_interface::return_type perform_command_mode_switch(
    const std::vector<std::string> & start_interfaces,
    const std::vector<std::string> & stop_interfaces) override;

  hardware_interface::return_type read(
    const rclcpp::Time & time, const rclcpp::Duration & period) override;

  hardware_interface::return_type write(
    const rclcpp::Time & time, const rclcpp::Duration & period) override;

private:
  void joint_state_callback(const sensor_msgs::msg::JointState::SharedPtr msg);
  void move_mit_callback(const agx_arm_msgs::msg::MoveMITMsg::SharedPtr msg);

  // ROS 2 node & pub/sub
  rclcpp::Node::SharedPtr node_;
  rclcpp::Publisher<agx_arm_msgs::msg::MoveMITMsg>::SharedPtr mit_cmd_pub_;
  rclcpp::Subscription<sensor_msgs::msg::JointState>::SharedPtr joint_state_sub_;
  rclcpp::Subscription<agx_arm_msgs::msg::MoveMITMsg>::SharedPtr mit_cmd_sub_;

  // Parameters
  std::string cmd_topic_;
  std::string state_topic_;
  std::vector<double> default_kp_;
  std::vector<double> default_kd_;
  std::vector<double> default_torque_;

  // Interfaces exposed to ros2_control
  std::vector<double> hw_state_positions_;
  std::vector<double> hw_state_velocities_;
  std::vector<double> hw_cmd_positions_;
  std::vector<double> hw_cmd_velocities_;

  // Internal buffers protected by mutex
  std::mutex data_mutex_;
  std::vector<double> latest_actual_positions_;
  std::vector<double> latest_actual_velocities_;
  std::vector<double> last_mit_p_des_;
  std::vector<double> last_mit_v_des_;
  std::vector<bool> has_mit_cmd_;

  bool controller_active_ = false;
};

}  // namespace piper_hardware_interface

#endif  // PIPER_HARDWARE_INTERFACE__PIPER_MIT_SYSTEM_HPP_
