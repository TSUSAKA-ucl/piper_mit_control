#include "piper_hardware_interface/piper_mit_system.hpp"

#include <sstream>
#include "hardware_interface/types/hardware_interface_type_values.hpp"
#include "pluginlib/class_list_macros.hpp"

namespace piper_hardware_interface
{

namespace
{
std::vector<double> parse_double_list(const std::string & str, size_t expected_size, double fallback)
{
  std::vector<double> result;
  std::stringstream ss(str);
  std::string item;
  while (std::getline(ss, item, ',')) {
    try {
      result.push_back(std::stod(item));
    } catch (...) {
      result.push_back(fallback);
    }
  }
  while (result.size() < expected_size) {
    result.push_back(fallback);
  }
  return result;
}
}  // namespace

hardware_interface::CallbackReturn PiperMitSystem::on_init(
  const hardware_interface::HardwareInfo & info)
{
  if (hardware_interface::SystemInterface::on_init(info) !=
    hardware_interface::CallbackReturn::SUCCESS)
  {
    return hardware_interface::CallbackReturn::ERROR;
  }

  const size_t num_joints = info_.joints.size();  // 6 joints (joint1..joint6)

  hw_state_positions_.assign(num_joints, 0.0);
  hw_state_velocities_.assign(num_joints, 0.0);
  hw_cmd_positions_.assign(num_joints, 0.0);
  hw_cmd_velocities_.assign(num_joints, 0.0);

  latest_actual_positions_.assign(num_joints, 0.0);
  latest_actual_velocities_.assign(num_joints, 0.0);
  last_mit_p_des_.assign(num_joints, 0.0);
  last_mit_v_des_.assign(num_joints, 0.0);
  has_mit_cmd_.assign(num_joints, false);

  cmd_topic_ = info_.hardware_parameters.count("cmd_topic")
    ? info_.hardware_parameters.at("cmd_topic")
    : "/control/move_mit";
  state_topic_ = info_.hardware_parameters.count("state_topic")
    ? info_.hardware_parameters.at("state_topic")
    : "/joint_states";

  std::string kp_str = info_.hardware_parameters.count("kp") ? info_.hardware_parameters.at("kp") : "";
  std::string kd_str = info_.hardware_parameters.count("kd") ? info_.hardware_parameters.at("kd") : "";
  std::string tq_str = info_.hardware_parameters.count("torque") ? info_.hardware_parameters.at("torque") : "";

  default_kp_ = parse_double_list(kp_str, num_joints, 10.0);
  default_kd_ = parse_double_list(kd_str, num_joints, 0.8);
  default_torque_ = parse_double_list(tq_str, num_joints, 0.0);

  node_ = std::make_shared<rclcpp::Node>("piper_mit_hardware_node");

  mit_cmd_pub_ = node_->create_publisher<agx_arm_msgs::msg::MoveMITMsg>(
    cmd_topic_, rclcpp::SensorDataQoS());

  joint_state_sub_ = node_->create_subscription<sensor_msgs::msg::JointState>(
    state_topic_, rclcpp::SensorDataQoS(),
    std::bind(&PiperMitSystem::joint_state_callback, this, std::placeholders::_1));

  // Subscribe to /control/move_mit to track the latest target commanded by MQTT bridge
  mit_cmd_sub_ = node_->create_subscription<agx_arm_msgs::msg::MoveMITMsg>(
    cmd_topic_, rclcpp::SensorDataQoS(),
    std::bind(&PiperMitSystem::move_mit_callback, this, std::placeholders::_1));

  return hardware_interface::CallbackReturn::SUCCESS;
}

std::vector<hardware_interface::StateInterface> PiperMitSystem::export_state_interfaces()
{
  std::vector<hardware_interface::StateInterface> state_interfaces;
  for (size_t i = 0; i < info_.joints.size(); ++i) {
    state_interfaces.emplace_back(
      info_.joints[i].name, hardware_interface::HW_IF_POSITION, &hw_state_positions_[i]);
    state_interfaces.emplace_back(
      info_.joints[i].name, hardware_interface::HW_IF_VELOCITY, &hw_state_velocities_[i]);
  }
  return state_interfaces;
}

std::vector<hardware_interface::CommandInterface> PiperMitSystem::export_command_interfaces()
{
  std::vector<hardware_interface::CommandInterface> command_interfaces;
  for (size_t i = 0; i < info_.joints.size(); ++i) {
    command_interfaces.emplace_back(
      info_.joints[i].name, hardware_interface::HW_IF_POSITION, &hw_cmd_positions_[i]);
    command_interfaces.emplace_back(
      info_.joints[i].name, hardware_interface::HW_IF_VELOCITY, &hw_cmd_velocities_[i]);
  }
  return command_interfaces;
}

hardware_interface::CallbackReturn PiperMitSystem::on_activate(
  const rclcpp_lifecycle::State & /*previous_state*/)
{
  controller_active_ = false;
  return hardware_interface::CallbackReturn::SUCCESS;
}

hardware_interface::CallbackReturn PiperMitSystem::on_deactivate(
  const rclcpp_lifecycle::State & /*previous_state*/)
{
  controller_active_ = false;
  return hardware_interface::CallbackReturn::SUCCESS;
}

hardware_interface::return_type PiperMitSystem::perform_command_mode_switch(
  const std::vector<std::string> & start_interfaces,
  const std::vector<std::string> & stop_interfaces)
{
  if (!start_interfaces.empty()) {
    controller_active_ = true;
    RCLCPP_INFO(node_->get_logger(), "JointTrajectoryController activated: taking over /control/move_mit");
  }
  if (!stop_interfaces.empty() && start_interfaces.empty()) {
    controller_active_ = false;
    RCLCPP_INFO(node_->get_logger(), "JointTrajectoryController deactivated: yielding /control/move_mit");
  }
  return hardware_interface::return_type::OK;
}

void PiperMitSystem::joint_state_callback(const sensor_msgs::msg::JointState::SharedPtr msg)
{
  std::lock_guard<std::mutex> lock(data_mutex_);
  for (size_t i = 0; i < msg->name.size(); ++i) {
    for (size_t j = 0; j < info_.joints.size(); ++j) {
      if (msg->name[i] == info_.joints[j].name) {
        if (i < msg->position.size()) {
          latest_actual_positions_[j] = msg->position[i];
        }
        if (i < msg->velocity.size()) {
          latest_actual_velocities_[j] = msg->velocity[i];
        }
        break;
      }
    }
  }
}

void PiperMitSystem::move_mit_callback(const agx_arm_msgs::msg::MoveMITMsg::SharedPtr msg)
{
  // Ignore messages published by ourselves while active
  if (controller_active_) {
    return;
  }

  std::lock_guard<std::mutex> lock(data_mutex_);
  for (size_t i = 0; i < msg->joint_index.size(); ++i) {
    int idx = msg->joint_index[i] - 1;  // 1-based to 0-based
    if (idx >= 0 && static_cast<size_t>(idx) < info_.joints.size()) {
      if (i < msg->p_des.size()) {
        last_mit_p_des_[idx] = msg->p_des[i];
        has_mit_cmd_[idx] = true;
      }
      if (i < msg->v_des.size()) {
        last_mit_v_des_[idx] = msg->v_des[i];
      }
    }
  }
}

hardware_interface::return_type PiperMitSystem::read(
  const rclcpp::Time & /*time*/, const rclcpp::Duration & /*period*/)
{
  // Spin internal node callbacks without blocking
  rclcpp::spin_some(node_);

  std::lock_guard<std::mutex> lock(data_mutex_);
  for (size_t i = 0; i < info_.joints.size(); ++i) {
    if (!controller_active_) {
      // While inactive, feed the last MIT target (or fallback to actual state)
      // so that joint_trajectory_controller starts cleanly from this exact state upon activation.
      if (has_mit_cmd_[i]) {
        hw_state_positions_[i] = last_mit_p_des_[i];
        hw_state_velocities_[i] = last_mit_v_des_[i];
      } else {
        hw_state_positions_[i] = latest_actual_positions_[i];
        hw_state_velocities_[i] = latest_actual_velocities_[i];
      }
    } else {
      // While active, feed actual joint feedback to joint_trajectory_controller
      hw_state_positions_[i] = latest_actual_positions_[i];
      hw_state_velocities_[i] = latest_actual_velocities_[i];
    }
  }

  return hardware_interface::return_type::OK;
}

hardware_interface::return_type PiperMitSystem::write(
  const rclcpp::Time & /*time*/, const rclcpp::Duration & /*period*/)
{
  if (!controller_active_) {
    return hardware_interface::return_type::OK;
  }

  agx_arm_msgs::msg::MoveMITMsg msg;
  const size_t n = info_.joints.size();
  msg.joint_index.resize(n);
  msg.p_des.resize(n);
  msg.v_des.resize(n);
  msg.kp.resize(n);
  msg.kd.resize(n);
  msg.torque.resize(n);

  for (size_t i = 0; i < n; ++i) {
    msg.joint_index[i] = static_cast<int32_t>(i + 1);  // 1-based index
    msg.p_des[i] = hw_cmd_positions_[i];
    msg.v_des[i] = hw_cmd_velocities_[i];
    msg.kp[i] = default_kp_[i];
    msg.kd[i] = default_kd_[i];
    msg.torque[i] = default_torque_[i];
  }

  msg.header.stamp = node_->now();
  mit_cmd_pub_->publish(msg);
  return hardware_interface::return_type::OK;
}

}  // namespace piper_hardware_interface

PLUGINLIB_EXPORT_CLASS(
  piper_hardware_interface::PiperMitSystem,
  hardware_interface::SystemInterface)
