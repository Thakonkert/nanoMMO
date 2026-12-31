#include "client/figures/fingers.h"

#include <array>
#include <vector>

#include <raymath.h>
#include "gtest/gtest.h"

#include "client/figures/rig.h"
#include "common/content/content.h"
#include "common/content/figures.h"
#include "common/content/rig.h"

namespace nanommo {
namespace {

class FingerJoints : public testing::Test {
 protected:
  FingerJoints()
      : content_(*ReadContent(NANOMMO_CONTENT)),
        model_(RigModel(Skeleton(content_.rig, 0))),
        hands_(FindHands(model_)) {}
  ~FingerJoints() override { UnloadModel(model_); }

  Vector3 At(int bone) const { return model_.currentPose[bone].translation; }

  Content content_;
  Model model_;
  std::array<HandBones, 2> hands_;
};

TEST_F(FingerJoints, AreInTheRigOnBothHands) {
  for (const HandBones& hand : hands_) {
    EXPECT_GE(hand.hand, 0);
    EXPECT_GT(hand.fingers, hand.hand);
    EXPECT_GT(hand.tips, hand.fingers);
    EXPECT_GT(hand.thumb, hand.hand);
  }
}

TEST_F(FingerJoints, TakeTheBodyAndTheGlovesAlong) {
  std::vector<std::vector<figures::Part>> all = {
      Unfold(content_.figures.body())};
  for (const auto& [id, item] : content_.items.by_id) {
    all.push_back(Unfold(item.look().parts()));
  }
  int fingers = 0;
  int thumbs = 0;
  for (const std::vector<figures::Part>& parts : all) {
    for (const figures::Part& part : OntoFingers(model_, parts, 1.0f)) {
      thumbs += part.bone().ends_with("Thumb") ? 1 : 0;
      for (const figures::Ring& ring : part.shell().rings()) {
        fingers += ring.bone().ends_with("Fingertips") ? 1 : 0;
      }
    }
  }
  EXPECT_GE(fingers, 12);
  EXPECT_GE(thumbs, 12);
}

TEST_F(FingerJoints, KeepTheirPlacesInTheBindPose) {
  for (const figures::Part& part :
       OntoFingers(model_, Unfold(content_.figures.body()), 1.0f)) {
    for (const figures::Ring& ring : part.shell().rings()) {
      if (ring.bone() == "LeftFingertips") {
        EXPECT_NEAR(model_.skeleton.bindPose[hands_[1].tips].translation.x +
                        ring.at().x() -
                        model_.skeleton.bindPose[hands_[1].hand].translation.x,
                    0.144f, 0.01f);
      }
    }
  }
}

TEST_F(FingerJoints, CloseTowardThePalmOnBothSides) {
  for (int hand = 0; hand < 2; ++hand) {
    const HandBones& bones = hands_[hand];
    Curl(bones, hand, 0.0f, model_);
    const Vector3 eased = At(bones.tips);
    Curl(bones, hand, 1.0f, model_);
    EXPECT_LT(At(bones.tips).y, eased.y - 0.017f);
    EXPECT_LT(std::abs(At(bones.tips).x - At(bones.hand).x),
              std::abs(eased.x - At(bones.hand).x) - 0.017f);
  }
}

}  // namespace
}  // namespace nanommo
