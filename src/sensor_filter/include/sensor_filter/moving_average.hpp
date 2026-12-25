// 移動平均の計算（ROS に依存しない部分。単体テストしやすいよう分けている）
//
// 直近 window_size 件の単純平均を求める。window_size 件たまるまでは、たまっている分で平均する。
//   例（window_size = 3）: 10 → 10、20 → 15、30 → 20、40 → 30（最も古い 10 が抜ける）
#pragma once

#include <cstddef>
#include <deque>
#include <optional>

namespace sensor_filter
{

class MovingAverage
{
public:
  // window_size が 0 なら std::invalid_argument を投げる
  explicit MovingAverage(std::size_t window_size);

  // 値を 1 つ加え、加えた後の平均を返す。
  // 数値でない値（NaN、無限大）は加えずに std::nullopt を返す。
  std::optional<double> add(double value);

  // たまっている値をすべて捨てる（通信が途切れたときに使う）
  void reset();

  // たまっている件数
  std::size_t count() const;

private:
  std::size_t window_size_;
  std::deque<double> values_;  // 先頭が最も古い値、末尾が最も新しい値
};

}  // namespace sensor_filter
