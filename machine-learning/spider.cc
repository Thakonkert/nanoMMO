#include <array>
#include <format>
#include <string>
#include <string_view>

#include "absl/base/no_destructor.h"
#include "machine-learning/creature.h"

namespace nanommo {
namespace {

/// Hip position in meters and yaw in degrees from straight ahead.
struct Mount {
  std::string_view x;
  std::string_view y;
  int angle;
};

constexpr std::array<Mount, 8> kMounts = {{
    {"0.0460", "0.0321", 40},
    {"0.0155", "0.0483", 75},
    {"-0.0155", "0.0483", 105},
    {"-0.0460", "0.0321", 140},
    {"0.0460", "-0.0321", -40},
    {"0.0155", "-0.0483", -75},
    {"-0.0155", "-0.0483", -105},
    {"-0.0460", "-0.0321", -140},
}};

/// Femur of 16 cm rising at 40 degrees, tibia of 24 cm falling at 70 degrees.
std::string Leg(std::string_view name, const Mount& mount) {
  return std::format(R"(
      <body name="{0}_coxa" pos="{1} {2} 0" euler="0 0 {3}">
        <joint name="{0}_yaw" axis="0 0 1" range="-35 35"/>
        <geom type="sphere" size="0.014" mass="0.01" rgba=".25 .2 .17 1"/>
        <body name="{0}_femur">
          <joint name="{0}_lift" axis="0 -1 0" range="-45 50"/>
          <geom type="capsule" fromto="0 0 0 0.1226 0 0.1028" size="0.011" mass="0.03" rgba=".3 .24 .2 1"/>
          <body name="{0}_tibia" pos="0.1226 0 0.1028">
            <joint name="{0}_knee" axis="0 -1 0" range="-50 50"/>
            <geom type="capsule" fromto="0 0 0 0.0821 0 -0.2255" size="0.008" mass="0.02" rgba=".22 .18 .15 1"/>
            <site name="{0}_tip" pos="0.0821 0 -0.2255" size="0.012"/>
          </body>
        </body>
      </body>)",
                     name, mount.x, mount.y, mount.angle);
}

Creature Build() {
  Creature c;
  c.name = "spider";
  // An alternating tetrapod, in which L1, R2, L3 and R4 swing first.
  c.legs = {{"L1", 0},   {"L2", 0.5}, {"L3", 0},   {"L4", 0.5},
            {"R1", 0.5}, {"R2", 0},   {"R3", 0.5}, {"R4", 0}};
  std::string legs;
  for (size_t i = 0; i < kMounts.size(); i++) {
    legs += Leg(c.legs[i].name, kMounts[i]);
  }
  c.xml = ModelXml(
      {.name = c.name,
       .joints = R"(damping="0.05" armature="0.01")",
       .actuators =
           R"(kp="15" kv="0.3" forcerange="-3 3" ctrlrange="-1.2 1.2")",
       .leg_joints = {"yaw", "lift", "knee"},
       .body = std::format(R"(    <body name="body" pos="0 0 0.2">
      <freejoint name="root"/>
      <geom name="thorax" type="ellipsoid" size="0.08 0.07 0.04" mass="0.6" rgba=".28 .22 .18 1"/>
      <geom name="abdomen" type="ellipsoid" size="0.11 0.09 0.075" pos="-0.17 0 0.03" mass="0.8" rgba=".33 .26 .2 1"/>
      <geom type="sphere" size="0.012" pos="0.07 0.025 0.02" mass="0" rgba=".05 .05 .05 1"/>
      <geom type="sphere" size="0.012" pos="0.07 -0.025 0.02" mass="0" rgba=".05 .05 .05 1"/>{}
    </body>)",
                           legs)},
      c.legs);
  // Drop of the tibia minus the rise of the femur.
  c.standing_height = 0.2255 - 0.1028;
  c.low_height = 0.07;
  c.fallen_height = 0.02;
  c.foot_radius = 0.008;
  c.strength = 3;
  c.swing_height = 0.035;
  c.fastest = {.forward = 0.6, .left = 0.3, .turn = 1.0};
  c.fastest_back = 0.2;
  c.easy = {.forward = 0.4, .left = 0.25, .turn = 0.8};
  c.easy_back = 0.15;
  c.arc = {.forward = 0.3, .turn = 0.5};
  c.speed_tolerance = 0.05;
  c.view_height = 0.15;
  return c;
}

}  // namespace

const Creature& Spider() {
  static const absl::NoDestructor<Creature> creature(Build());
  return *creature;
}

}  // namespace nanommo
