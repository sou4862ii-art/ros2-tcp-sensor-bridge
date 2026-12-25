#include "sensor_filter/moving_average.hpp"

#include <cmath>
#include <numeric>
#include <stdexcept>

namespace sensor_filter
{

MovingAverage::MovingAverage(std::size_t window_size)
: window_size_(window_size)
{
  if (window_size == 0) {
    throw std::invalid_argument("window_size は 1 以上にしてください");
  }
}

std::optional<double> MovingAverage::add(double value)
{
  // 1. value が数値でなければ（NaN、無限大）、何も変えずに std::nullopt を返す
  if (!std::isfinite(value)) {
    return std::nullopt;
  }

  // 2. value を values_ の末尾に加える
  values_.push_back(value);

  // 3. 件数が window_size_ を超えたら、先頭（最も古い値）を捨てる
  if (values_.size() > window_size_) {
    values_.pop_front(); // values_ が std::vector の場合は values_.erase(values_.begin());
  }

  // 4. values_ の平均を返す
  const double sum = std::accumulate(values_.begin(), values_.end(), 0.0);
  return sum / static_cast<double>(values_.size());
}

void MovingAverage::reset()
{
  // values_ を空にする
  values_.clear();
}

std::size_t MovingAverage::count() const
{
  // values_ の件数を返す
  return values_.size();
}

}  // namespace sensor_filter