#include <gtest/gtest.h>

#include "SkerbLightKeys.h"

namespace {
struct Rail {
  int level;
  int remembered;
  void set(const int next) {
    level = next;
    remembered = SkerbLightKeys::remember(level, remembered);
  }
  void tap() { set(SkerbLightKeys::afterTap(level, remembered)); }
  void hold() { set(SkerbLightKeys::afterHold(level, remembered)); }
};
}  // namespace

TEST(SkerbLightKeys, TapAndHoldKeepTheLevelInBetween) {
  Rail sun{37, 37};
  sun.hold();
  EXPECT_EQ(sun.level, 100);
  sun.hold();
  EXPECT_EQ(sun.level, 37);
  sun.tap();
  EXPECT_EQ(sun.level, 0);
  sun.hold();
  EXPECT_EQ(sun.level, 100);
  sun.hold();
  EXPECT_EQ(sun.level, 37);
  sun.tap();
  EXPECT_EQ(sun.level, 0);
  sun.tap();
  EXPECT_EQ(sun.level, 37);
}

TEST(SkerbLightKeys, DraggingToAnEndDoesNotReplaceTheRememberedLevel) {
  Rail flame{50, 50};
  flame.set(62);
  flame.set(0);
  flame.tap();
  EXPECT_EQ(flame.level, 62);
  flame.set(100);
  flame.hold();
  EXPECT_EQ(flame.level, 62);
}
