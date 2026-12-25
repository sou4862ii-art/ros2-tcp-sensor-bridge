// 温度の移動平均を計算し、別のトピックに流すノード
//
//   sensor/temperature (sensor_msgs/Temperature) ─┐
//   bridge/status      (std_msgs/String)         ─┴─> [moving_average_node] ─> sensor/temperature_avg
//
// 通信が途切れたら、たまっている値を捨てる。途切れる前の古い値と混ぜて平均しないため。
#include <cinttypes>
#include <cstdint>
#include <exception>
#include <memory>
#include <stdexcept>
#include <string>

#include "rclcpp/rclcpp.hpp"
#include "sensor_filter/moving_average.hpp"
#include "sensor_msgs/msg/temperature.hpp"
#include "std_msgs/msg/string.hpp"

namespace sensor_filter
{

class MovingAverageNode : public rclcpp::Node
{
public:
  MovingAverageNode()
  : Node("moving_average"), average_(read_window_size())
  {
    // 受け取る側（subscriber）: 温度が届くたびに on_temperature が呼ばれる
    temp_sub_ = create_subscription<sensor_msgs::msg::Temperature>(
      "sensor/temperature", 10,
      [this](const sensor_msgs::msg::Temperature & msg) {on_temperature(msg);});
    // ブリッジ側と同じく transient_local にして、起動が後でも最新の状態を受け取る
    status_sub_ = create_subscription<std_msgs::msg::String>(
      "bridge/status", rclcpp::QoS(1).transient_local(),
      [this](const std_msgs::msg::String & msg) {on_status(msg);});
    // 送る側（publisher）
    avg_pub_ = create_publisher<sensor_msgs::msg::Temperature>("sensor/temperature_avg", 10);
  }

private:
  std::size_t read_window_size()
  {
    const std::int64_t n = declare_parameter<std::int64_t>("window_size", 5);
    if (n < 1 || n > 1000) {
      throw std::invalid_argument(
              "window_size は 1〜1000 にしてください（指定値 " + std::to_string(n) + "）");
    }
    RCLCPP_INFO(get_logger(), "直近 %" PRId64 " 件の移動平均を出します", n);
    return static_cast<std::size_t>(n);
  }

  void on_temperature(const sensor_msgs::msg::Temperature & msg)
  {
    const auto average = average_.add(msg.temperature);
    if (!average) {
      RCLCPP_WARN_THROTTLE(
        get_logger(), *get_clock(), 5000, "平均に使えない値を捨てました: %f", msg.temperature);
      return;
    }
    sensor_msgs::msg::Temperature out;
    out.header = msg.header;  // 最も新しいデータの時刻と frame_id をそのまま使う
    out.temperature = *average;
    out.variance = 0.0;  // 不明
    avg_pub_->publish(out);
  }

  void on_status(const std_msgs::msg::String & msg)
  {
    if (msg.data == "connected" || average_.count() == 0) {
      return;
    }
    RCLCPP_INFO(
      get_logger(), "通信が途切れたため、たまっていた %zu 件を捨てます（%s）",
      average_.count(), msg.data.c_str());
    average_.reset();
  }

  MovingAverage average_;
  rclcpp::Subscription<sensor_msgs::msg::Temperature>::SharedPtr temp_sub_;
  rclcpp::Subscription<std_msgs::msg::String>::SharedPtr status_sub_;
  rclcpp::Publisher<sensor_msgs::msg::Temperature>::SharedPtr avg_pub_;
};

}  // namespace sensor_filter

int main(int argc, char ** argv)
{
  rclcpp::init(argc, argv);
  int result = 0;
  try {
    rclcpp::spin(std::make_shared<sensor_filter::MovingAverageNode>());
  } catch (const std::exception & e) {
    RCLCPP_ERROR(rclcpp::get_logger("moving_average"), "起動できません: %s", e.what());
    result = 1;
  }
  rclcpp::shutdown();
  return result;
}
