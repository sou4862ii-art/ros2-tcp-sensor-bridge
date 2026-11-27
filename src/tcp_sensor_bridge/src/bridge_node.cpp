// TCP で届く計測データを ROS2 のトピックに流すブリッジノード
//
//   装置(TCP サーバー) --"temp1,25.31\n"--> [bridge_node] --sensor_msgs/Temperature--> sensor/temperature
//                                                        --std_msgs/String---------> bridge/status
//
// 実機の通信で起こりがちなことに備えている:
//   - 接続できない／途中で切れる → 待ち時間を延ばしながら再接続（1 秒 → 2 秒 → … 最大 max_reconnect_interval）
//   - データが途絶える            → stale_timeout 秒届かなければ状態を "stale" にする
//   - 形式の崩れた行              → 読み飛ばして件数を数え、警告を出す（ノードは止めない）
//   - 改行の来ない長いデータ      → 一定の長さで捨てる
#include <arpa/inet.h>
#include <netdb.h>
#include <poll.h>
#include <sys/socket.h>
#include <unistd.h>

#include <algorithm>
#include <atomic>
#include <cerrno>
#include <chrono>
#include <cstring>
#include <memory>
#include <string>
#include <thread>
#include <vector>

#include "rclcpp/rclcpp.hpp"
#include "sensor_msgs/msg/temperature.hpp"
#include "std_msgs/msg/string.hpp"
#include "tcp_sensor_bridge/line_parser.hpp"

using namespace std::chrono_literals;

namespace tcp_sensor_bridge
{

class BridgeNode : public rclcpp::Node
{
public:
  BridgeNode()
  : Node("tcp_sensor_bridge")
  {
    host_ = declare_parameter<std::string>("host", "127.0.0.1");
    port_ = declare_parameter<int>("port", 5000);
    frame_id_ = declare_parameter<std::string>("frame_id", "sensor");
    sensor_id_filter_ = declare_parameter<std::string>("sensor_id", "");  // 空なら全部受け付ける
    reconnect_interval_ = declare_parameter<double>("reconnect_interval", 1.0);
    max_reconnect_interval_ = declare_parameter<double>("max_reconnect_interval", 8.0);
    stale_timeout_ = declare_parameter<double>("stale_timeout", 2.0);

    temp_pub_ = create_publisher<sensor_msgs::msg::Temperature>("sensor/temperature", 10);
    // 状態は、あとから購読したノードにも最新の 1 件が届くよう transient_local にする
    status_pub_ = create_publisher<std_msgs::msg::String>(
      "bridge/status", rclcpp::QoS(1).transient_local());

    worker_ = std::thread([this] {run();});
    RCLCPP_INFO(get_logger(), "接続先 %s:%d", host_.c_str(), port_);
  }

  ~BridgeNode() override
  {
    stop_ = true;
    if (worker_.joinable()) {
      worker_.join();
    }
  }

private:
  // ---- 受信ループ（別スレッド） ----
  void run()
  {
    double wait = reconnect_interval_;
    while (!stop_ && rclcpp::ok()) {
      set_status("connecting");
      const int fd = connect_to_device();
      if (fd < 0) {
        set_status("disconnected");
        RCLCPP_WARN(get_logger(), "接続できません。%.1f 秒後に再接続します", wait);
        sleep_for(wait);
        wait = std::min(wait * 2.0, max_reconnect_interval_);  // 待ち時間を延ばす
        continue;
      }
      wait = reconnect_interval_;  // つながったら待ち時間を元に戻す
      set_status("connected");
      RCLCPP_INFO(get_logger(), "接続しました");
      receive_loop(fd);
      ::close(fd);
      if (!stop_) {
        set_status("disconnected");
        RCLCPP_WARN(get_logger(), "切断されました。%.1f 秒後に再接続します", wait);
        sleep_for(wait);
      }
    }
  }

  int connect_to_device()
  {
    addrinfo hints{};
    hints.ai_family = AF_INET;
    hints.ai_socktype = SOCK_STREAM;
    addrinfo * res = nullptr;
    if (::getaddrinfo(host_.c_str(), std::to_string(port_).c_str(), &hints, &res) != 0) {
      return -1;
    }
    const int fd = ::socket(res->ai_family, res->ai_socktype, res->ai_protocol);
    if (fd >= 0 && ::connect(fd, res->ai_addr, res->ai_addrlen) != 0) {
      ::close(fd);
      ::freeaddrinfo(res);
      return -1;
    }
    ::freeaddrinfo(res);
    return fd;
  }

  void receive_loop(int fd)
  {
    LineBuffer buffer;
    std::vector<std::string> lines;
    char chunk[512];
    auto last_data = std::chrono::steady_clock::now();
    bool stale = false;

    while (!stop_ && rclcpp::ok()) {
      pollfd p{fd, POLLIN, 0};
      const int r = ::poll(&p, 1, 200);  // 200ms ごとに、停止要求とデータの途絶えを確かめる
      if (r < 0 && errno != EINTR) {
        return;
      }
      if (r > 0) {
        const ssize_t n = ::recv(fd, chunk, sizeof(chunk), 0);
        if (n <= 0) {
          return;  // 相手が切断した（0）か、エラー
        }
        lines.clear();
        if (!buffer.append(chunk, static_cast<std::size_t>(n), lines)) {
          ++malformed_;
          RCLCPP_WARN(get_logger(), "改行の無い長すぎるデータを捨てました");
        }
        for (const auto & line : lines) {
          if (handle_line(line)) {
            last_data = std::chrono::steady_clock::now();
            if (stale) {
              stale = false;
              set_status("connected");
            }
          }
        }
      }
      const double silent = std::chrono::duration<double>(
        std::chrono::steady_clock::now() - last_data).count();
      if (!stale && silent > stale_timeout_) {
        stale = true;
        set_status("stale");
        RCLCPP_WARN(get_logger(), "%.1f 秒間データが届いていません", silent);
      }
    }
  }

  // 1 行を処理する。正しいデータとして発行できたら true
  bool handle_line(const std::string & line)
  {
    const auto reading = parse_line(line);
    if (!reading) {
      ++malformed_;
      RCLCPP_WARN(get_logger(), "形式の崩れた行を読み飛ばしました（累計 %zu 件）: '%s'",
        malformed_.load(), line.c_str());
      return false;
    }
    if (!sensor_id_filter_.empty() && reading->sensor_id != sensor_id_filter_) {
      return false;
    }
    sensor_msgs::msg::Temperature msg;
    msg.header.stamp = now();
    msg.header.frame_id = frame_id_;
    msg.temperature = reading->value;
    msg.variance = 0.0;  // 分散は不明
    temp_pub_->publish(msg);
    ++received_;
    return true;
  }

  void set_status(const std::string & s)
  {
    if (s == last_status_) {
      return;
    }
    last_status_ = s;
    std_msgs::msg::String msg;
    msg.data = s;
    status_pub_->publish(msg);
  }

  void sleep_for(double seconds)
  {
    // 停止要求にすぐ反応できるよう、細かく区切って待つ
    const auto until = std::chrono::steady_clock::now() + std::chrono::duration<double>(seconds);
    while (!stop_ && rclcpp::ok() && std::chrono::steady_clock::now() < until) {
      std::this_thread::sleep_for(50ms);
    }
  }

  std::string host_;
  int port_;
  std::string frame_id_;
  std::string sensor_id_filter_;
  double reconnect_interval_;
  double max_reconnect_interval_;
  double stale_timeout_;

  rclcpp::Publisher<sensor_msgs::msg::Temperature>::SharedPtr temp_pub_;
  rclcpp::Publisher<std_msgs::msg::String>::SharedPtr status_pub_;
  std::string last_status_;
  std::atomic<bool> stop_{false};
  std::atomic<std::size_t> received_{0};
  std::atomic<std::size_t> malformed_{0};
  std::thread worker_;
};

}  // namespace tcp_sensor_bridge

int main(int argc, char ** argv)
{
  rclcpp::init(argc, argv);
  auto node = std::make_shared<tcp_sensor_bridge::BridgeNode>();
  rclcpp::spin(node);
  rclcpp::shutdown();
  return 0;
}
