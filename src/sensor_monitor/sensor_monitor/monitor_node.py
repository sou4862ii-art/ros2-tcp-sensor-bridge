"""温度を監視し、異常ならロボット（turtlesim の亀）を止めるノード

  sensor/temperature (sensor_msgs/Temperature) ─┐
  bridge/status      (std_msgs/String)         ─┼─> [monitor_node] ─> turtle1/cmd_vel (geometry_msgs/Twist)
                                                 │                 └> monitor/state  (std_msgs/String)

10Hz で判断し、RUN なら亀を円を描くように動かし、STOP なら速度 0 を送る。
状態が変わったときだけ、monitor/state とログに理由を出す。
"""
import rclpy
from geometry_msgs.msg import Twist
from rclpy.node import Node
from rclpy.qos import DurabilityPolicy, QoSProfile
from sensor_msgs.msg import Temperature
from std_msgs.msg import String

from sensor_monitor.monitor_logic import RUN, MonitorLogic


class MonitorNode(Node):
    def __init__(self):
        super().__init__('sensor_monitor')
        self.logic = MonitorLogic(
            threshold_high=self.declare_parameter('threshold_high', 30.0).value,
            hysteresis=self.declare_parameter('hysteresis', 1.0).value,
            stale_timeout=self.declare_parameter('stale_timeout', 2.0).value,
        )
        self.linear_speed = self.declare_parameter('linear_speed', 1.5).value
        self.angular_speed = self.declare_parameter('angular_speed', 1.0).value

        self.create_subscription(Temperature, 'sensor/temperature', self.on_temperature, 10)
        # ブリッジ側と同じく transient_local にして、起動が後でも最新の状態を受け取る
        status_qos = QoSProfile(depth=1, durability=DurabilityPolicy.TRANSIENT_LOCAL)
        self.create_subscription(String, 'bridge/status', self.on_status, status_qos)
        self.cmd_pub = self.create_publisher(Twist, 'turtle1/cmd_vel', 10)
        self.state_pub = self.create_publisher(String, 'monitor/state', status_qos)

        self._last_state = None
        self.create_timer(0.1, self.on_timer)
        self.get_logger().info(
            f'しきい値 {self.logic.threshold_high}（解除 {self.logic.threshold_high - self.logic.hysteresis} 未満）'
            f'、データ途絶の判定 {self.logic.stale_timeout} 秒')

    def _now(self) -> float:
        return self.get_clock().now().nanoseconds / 1e9

    def on_temperature(self, msg: Temperature) -> None:
        self.logic.on_value(msg.temperature, self._now())

    def on_status(self, msg: String) -> None:
        self.logic.on_bridge_status(msg.data)

    def on_timer(self) -> None:
        d = self.logic.decide(self._now())
        cmd = Twist()
        if d.state == RUN:
            cmd.linear.x = self.linear_speed
            cmd.angular.z = self.angular_speed
        self.cmd_pub.publish(cmd)

        if d.state != self._last_state:
            self._last_state = d.state
            self.state_pub.publish(String(data=f'{d.state}: {d.reason}'))
            if d.state == RUN:
                self.get_logger().info(f'運転再開: {d.reason}')
            else:
                self.get_logger().warning(f'停止: {d.reason}')


def main(args=None):
    rclpy.init(args=args)
    node = MonitorNode()
    try:
        rclpy.spin(node)
    except KeyboardInterrupt:
        pass
    finally:
        node.destroy_node()
        if rclpy.ok():
            rclpy.shutdown()


if __name__ == '__main__':
    main()
