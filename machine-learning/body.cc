#include "machine-learning/body.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <string>

#include "absl/log/check.h"

namespace nanommo {

CreatureBody::CreatureBody(const Creature& creature) : creature_(creature) {
  const std::string& xml = creature_.xml;
  // MuJoCo loads from files or from an in-memory virtual file system.
  mjVFS vfs;
  mj_defaultVFS(&vfs);
  CHECK_EQ(mj_addBufferVFS(&vfs, "creature.xml", xml.data(), xml.size()), 0);
  std::array<char, 1000> error{};
  model_ = mj_loadXML("creature.xml", &vfs, error.data(), error.size());
  mj_deleteVFS(&vfs);
  CHECK(model_ != nullptr) << creature_.name << ": " << error.data();
  CHECK_EQ(model_->nu, creature_.joints());
  CHECK_EQ(model_->nsensordata, creature_.legs.size());
  data_ = mj_makeData(model_);
  for (const CreatureLeg& leg : creature_.legs) {
    const std::string site = leg.name + "_tip";
    feet_.push_back(mj_name2id(model_, mjOBJ_SITE, site.c_str()));
    CHECK_GE(feet_.back(), 0) << site;
  }
}

CreatureBody::~CreatureBody() {
  mj_deleteData(data_);
  mj_deleteModel(model_);
}

void CreatureBody::Reset(double x, double y, double z, double yaw) {
  mj_resetData(model_, data_);
  // qpos[0..2] is the position and qpos[3..6] the orientation as a quaternion.
  data_->qpos[0] = x;
  data_->qpos[1] = y;
  data_->qpos[2] = z + creature_.standing_height + 0.03;
  data_->qpos[3] = std::cos(yaw / 2);
  data_->qpos[6] = std::sin(yaw / 2);
  mj_forward(model_, data_);
}

void CreatureBody::Step(std::span<const float> action) {
  CHECK_EQ(action.size(), model_->nu);
  for (int i = 0; i < model_->nu; i++) {
    data_->ctrl[i] =
        kActionScale * std::clamp(static_cast<double>(action[i]), -1.0, 1.0);
  }
  for (int k = 0; k < kSubsteps; k++) mj_step(model_, data_);
}

BodySense CreatureBody::Sense() const {
  // Rotation from the body frame to the world frame, row-major.
  const mjtNum* r = data_->xmat + 9 * 1;
  BodySense sense;
  for (int i = 0; i < 3; i++) {
    sense.velocity[i] = r[0 + i] * data_->qvel[0] + r[3 + i] * data_->qvel[1] +
                        r[6 + i] * data_->qvel[2];
    sense.down[i] = -r[6 + i];
    // For a free joint, qvel has the angular velocity in the body frame.
    sense.spin[i] = data_->qvel[3 + i];
  }
  return sense;
}

PerLeg<bool> CreatureBody::FeetDown() const {
  PerLeg<bool> down(feet_.size());
  for (size_t i = 0; i < down.size(); i++) {
    down[i] = data_->sensordata[i] > 0.01;
  }
  return down;
}

PerLeg<std::array<double, 3>> CreatureBody::Feet() const {
  PerLeg<std::array<double, 3>> feet(feet_.size());
  for (size_t i = 0; i < feet.size(); i++) {
    for (int k = 0; k < 3; k++) feet[i][k] = data_->site_xpos[3 * feet_[i] + k];
  }
  return feet;
}

bool CreatureBody::Fallen(double height) const {
  return Sense().down[2] > -0.4 || height < creature_.fallen_height;
}

}  // namespace nanommo
