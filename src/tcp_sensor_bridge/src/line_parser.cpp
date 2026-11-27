#include "tcp_sensor_bridge/line_parser.hpp"

#include <cerrno>
#include <cmath>
#include <cstdlib>

namespace tcp_sensor_bridge
{

namespace
{
std::string trim(const std::string & s)
{
  const char * ws = " \t\r\n";
  const auto begin = s.find_first_not_of(ws);
  if (begin == std::string::npos) {
    return "";
  }
  const auto end = s.find_last_not_of(ws);
  return s.substr(begin, end - begin + 1);
}
}  // namespace

std::optional<Reading> parse_line(const std::string & raw)
{
  const std::string line = trim(raw);
  const auto comma = line.find(',');
  if (comma == std::string::npos || line.find(',', comma + 1) != std::string::npos) {
    return std::nullopt;  // カンマが無い、または 2 つ以上ある
  }
  const std::string id = trim(line.substr(0, comma));
  const std::string num = trim(line.substr(comma + 1));
  if (id.empty() || num.empty()) {
    return std::nullopt;
  }

  errno = 0;
  char * end = nullptr;
  const double value = std::strtod(num.c_str(), &end);
  if (end != num.c_str() + num.size() || errno == ERANGE || !std::isfinite(value)) {
    return std::nullopt;  // 数字以外が混ざっている、範囲外、無限大・NaN
  }
  return Reading{id, value};
}

bool LineBuffer::append(const char * data, std::size_t size, std::vector<std::string> & lines)
{
  bool ok = true;
  for (std::size_t i = 0; i < size; ++i) {
    const char c = data[i];
    if (c == '\n') {
      if (!discarding_) {
        lines.push_back(buffer_);
      }
      buffer_.clear();
      discarding_ = false;
    } else if (discarding_) {
      continue;  // 長すぎた行の残りは、次の改行まで捨てる
    } else if (buffer_.size() >= max_line_length_) {
      buffer_.clear();
      discarding_ = true;
      ok = false;
    } else {
      buffer_.push_back(c);
    }
  }
  return ok;
}

}  // namespace tcp_sensor_bridge
