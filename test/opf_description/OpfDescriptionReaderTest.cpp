#include <gtest/gtest.h>

#include <algorithm>
#include <string>

#include "OpfDescriptionReader.h"

namespace {
std::string read(const std::string& opf, const size_t chunk) {
  OpfDescriptionReader reader;
  for (size_t at = 0; at < opf.size(); at += chunk) {
    const size_t size = std::min(chunk, opf.size() - at);
    if (reader.write(reinterpret_cast<const uint8_t*>(opf.data()) + at, size) != size) break;
  }
  return reader.text();
}
}  // namespace

TEST(OpfDescriptionReader, ReadsPlainTextAcrossAnyChunkSize) {
  const std::string opf =
      "<package><metadata><dc:title>T</dc:title><dc:description id=\"d\">&lt;p&gt;A &amp;amp; B&lt;/p&gt; "
      "caf&#233;</dc:description></metadata></package>";
  for (const size_t chunk : {size_t{1}, size_t{7}, size_t{512}}) {
    const std::string text = read(opf, chunk);
    EXPECT_NE(text.find("A & B"), std::string::npos) << text;
    EXPECT_NE(text.find("caf\xC3\xA9"), std::string::npos) << text;
    EXPECT_EQ(text.find('<'), std::string::npos) << text;
  }
}

TEST(OpfDescriptionReader, MissingOrUnfinishedDescriptionIsHarmless) {
  EXPECT_EQ(read("<package><metadata><dc:title>T</dc:title></metadata></package>", 5), "");
  EXPECT_EQ(read("<metadata><dc:description/></metadata>", 5), "");
  EXPECT_LE(read("<metadata><dc:description>" + std::string(20000, 'a'), 64).size(), OpfDescriptionReader::kMaxBytes);
}
