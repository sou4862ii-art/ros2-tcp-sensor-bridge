// 受信データの切り出しと解釈（ROS に依存しない部分。単体テストしやすいよう分けている）
//
// 装置からは "temp1,25.31\n" のような 1 行 1 データの文字列が届く。
// TCP は区切りを保証しないため、1 回の受信で行の途中までしか届かないことや、
// 複数行がまとめて届くことがある。LineBuffer はそれを 1 行ずつに切り出す。
#pragma once

#include <cstddef>
#include <optional>
#include <string>
#include <vector>

namespace tcp_sensor_bridge
{

struct Reading
{
  std::string sensor_id;
  double value;
};

// 1 行を解釈する。形式が崩れていれば std::nullopt を返す。
//   正しい形式: <センサー名>,<値>   （前後の空白・行末の \r は許す）
//   崩れている例: "temp1,abc" / "temp1" / ",25.0" / "temp1,1e999"（無限大）/ "a,1,2"
std::optional<Reading> parse_line(const std::string & line);

// 受信したバイト列を溜めて、改行ごとに 1 行ずつ取り出す。
// 改行が来ないまま max_line_length を超えたら、その分は捨てて false を返す（壊れたデータ対策）。
class LineBuffer
{
public:
  explicit LineBuffer(std::size_t max_line_length = 256)
  : max_line_length_(max_line_length) {}

  // 受信したデータを追加し、そろった行を lines に追加する。
  // 長すぎる行を捨てたときは false を返す。
  bool append(const char * data, std::size_t size, std::vector<std::string> & lines);

  void clear()
  {
    buffer_.clear();
    discarding_ = false;
  }
  std::size_t pending() const {return buffer_.size();}

private:
  std::size_t max_line_length_;
  std::string buffer_;
  bool discarding_ = false;  // 長すぎる行を、次の改行まで読み飛ばしている途中
};

}  // namespace tcp_sensor_bridge
