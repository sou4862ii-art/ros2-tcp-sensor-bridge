#include <gtest/gtest.h>

#include <string>
#include <vector>

#include "tcp_sensor_bridge/line_parser.hpp"

using tcp_sensor_bridge::LineBuffer;
using tcp_sensor_bridge::parse_line;

TEST(ParseLine, AcceptsNormalLine)
{
  const auto r = parse_line("temp1,25.31");
  ASSERT_TRUE(r.has_value());
  EXPECT_EQ(r->sensor_id, "temp1");
  EXPECT_DOUBLE_EQ(r->value, 25.31);
}

TEST(ParseLine, AcceptsSpacesAndCarriageReturn)
{
  const auto r = parse_line("  temp1 , -3.5 \r");
  ASSERT_TRUE(r.has_value());
  EXPECT_EQ(r->sensor_id, "temp1");
  EXPECT_DOUBLE_EQ(r->value, -3.5);
}

TEST(ParseLine, RejectsMalformedLines)
{
  for (const std::string bad : {"", "####", "temp1", ",25.0", "temp1,", "temp1,abc",
      "temp1,25.0x", "temp1,1,2", "temp1,1e999", "temp1,nan", "temp1,inf"})
  {
    EXPECT_FALSE(parse_line(bad).has_value()) << "'" << bad << "' は不正として扱うべき";
  }
}

TEST(LineBuffer, SplitsLinesAcrossChunks)
{
  LineBuffer buf;
  std::vector<std::string> lines;
  const std::string a = "temp1,25.0\ntemp1,2";
  const std::string b = "6.0\ntemp1,27.0\n";
  EXPECT_TRUE(buf.append(a.data(), a.size(), lines));
  ASSERT_EQ(lines.size(), 1u);
  EXPECT_EQ(lines[0], "temp1,25.0");
  EXPECT_EQ(buf.pending(), 7u);  // "temp1,2" が残っている
  EXPECT_TRUE(buf.append(b.data(), b.size(), lines));
  ASSERT_EQ(lines.size(), 3u);
  EXPECT_EQ(lines[1], "temp1,26.0");
  EXPECT_EQ(lines[2], "temp1,27.0");
}

TEST(LineBuffer, DropsOverlongLineUntilNextNewline)
{
  LineBuffer buf(8);
  std::vector<std::string> lines;
  const std::string data = "0123456789abcdef\ntemp1,1\n";
  EXPECT_FALSE(buf.append(data.data(), data.size(), lines));
  ASSERT_EQ(lines.size(), 1u);  // 長すぎる行は捨て、次の行だけ取り出す
  EXPECT_EQ(lines[0], "temp1,1");
}
