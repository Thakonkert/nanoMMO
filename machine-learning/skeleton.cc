#include <format>
#include <string>
#include <string_view>

#include "absl/base/no_destructor.h"
#include "machine-learning/creature.h"

namespace nanommo {
namespace {

constexpr std::string_view kBone = R"(rgba=".90 .86 .78 1")";
constexpr std::string_view kDark = R"(rgba=".68 .63 .54 1")";
constexpr std::string_view kEye = R"(rgba=".28 .9 1 1")";
/// Without contacts and without mass.
constexpr std::string_view kLook = R"(contype="0" conaffinity="0" mass="0")";

/// Of the pelvis above the ground, with the knees a little bent.
constexpr double kHeight = 0.84;

std::string Leg(std::string_view name, double side) {
  return std::format(R"(
      <body name="{0}_thigh" pos="0 {1:.3f} -0.03">
        <joint name="{0}_turn" axis="0 0 {2}" range="-35 35"/>
        <joint name="{0}_out" axis="{2} 0 0" range="-25 40"/>
        <joint name="{0}_hip" axis="0 1 0" range="-85 50"/>
        <geom type="sphere" size="0.04" mass="0.4" {4}/>
        <geom type="capsule" fromto="0 0 0 0.09 0 -0.37" size="0.024" mass="1.8" {3}/>
        <body name="{0}_shank" pos="0.09 0 -0.37">
          <joint name="{0}_knee" axis="0 1 0" range="-15 85"/>
          <geom type="sphere" size="0.034" mass="0.2" {4}/>
          <geom type="capsule" fromto="0 0.012 0 -0.09 0.012 -0.37" size="0.017" mass="0.7" {3}/>
          <geom type="capsule" fromto="0 -0.018 0 -0.09 -0.018 -0.37" size="0.010" mass="0.2" {3}/>
          <body name="{0}_foot" pos="-0.09 0 -0.37">
            <joint name="{0}_ankle" axis="0 1 0" range="-45 45"/>
            <geom type="sphere" size="0.026" mass="0.1" {4}/>
            <geom type="sphere" size="0.022" pos="-0.055 0.025 -0.048" mass="0.1" {3}/>
            <geom type="sphere" size="0.022" pos="-0.055 -0.025 -0.048" mass="0.1" {3}/>
            <geom type="sphere" size="0.022" pos="0.125 0.04 -0.048" mass="0.1" {3}/>
            <geom type="sphere" size="0.022" pos="0.125 -0.04 -0.048" mass="0.1" {3}/>
            <geom type="capsule" fromto="0 0 0 -0.055 0 -0.045" size="0.016" {5} {3}/>
            <geom type="capsule" fromto="0 0 -0.01 0.125 0.04 -0.048" size="0.011" {5} {3}/>
            <geom type="capsule" fromto="0 0 -0.01 0.13 0 -0.048" size="0.011" {5} {3}/>
            <geom type="capsule" fromto="0 0 -0.01 0.125 -0.04 -0.048" size="0.011" {5} {3}/>
            <site name="{0}_tip" type="box" pos="0.035 0 -0.048" size="0.12 0.07 0.035"/>
          </body>
        </body>
      </body>)",
                     name, 0.085 * side, side, kBone, kDark, kLook);
}

/// Stretched out ahead. A part of the body, without joints.
std::string Arm(double side) {
  return std::format(R"(
      <geom type="capsule" fromto="0 0 0.50 0 {0:.3f} 0.51" size="0.014" {2} {1}/>
      <geom type="sphere" size="0.032" pos="0 {0:.3f} 0.50" mass="0.2" {3}/>
      <geom type="capsule" fromto="0 {0:.3f} 0.50 0.20 {4:.3f} 0.34" size="0.017" mass="0.4" {1}/>
      <geom type="sphere" size="0.025" pos="0.20 {4:.3f} 0.34" {2} {3}/>
      <geom type="capsule" fromto="0.20 {4:.3f} 0.34 0.43 {5:.3f} 0.43" size="0.013" mass="0.3" {1}/>
      <geom type="capsule" fromto="0.43 {5:.3f} 0.43 0.53 {6:.3f} 0.41" size="0.008" {2} {1}/>
      <geom type="capsule" fromto="0.43 {5:.3f} 0.43 0.54 {5:.3f} 0.42" size="0.008" {2} {1}/>
      <geom type="capsule" fromto="0.43 {5:.3f} 0.43 0.53 {7:.3f} 0.41" size="0.008" {2} {1}/>)",
                     0.17 * side, kBone, kLook, kDark, 0.19 * side, 0.15 * side,
                     0.18 * side, 0.12 * side);
}

/// Pairs of ribs from the spine round to the breastbone.
std::string Ribs() {
  std::string ribs;
  for (int i = 0; i < 5; i++) {
    const double z = 0.28 + 0.045 * i;
    const double wide = 0.10 + 0.008 * i;
    for (int side : {-1, 1}) {
      ribs += std::format(
          R"(
      <geom type="capsule" fromto="-0.03 0 {0:.3f} 0.02 {1:.3f} {2:.3f}" size="0.010" {3} {4}/>
      <geom type="capsule" fromto="0.02 {1:.3f} {2:.3f} 0.09 0 {5:.3f}" size="0.009" {3} {4}/>)",
          z, side * wide, z - 0.01, kLook, kBone, z - 0.035);
    }
  }
  return ribs;
}

Creature Build() {
  Creature c;
  c.name = "skeleton";
  c.legs = {{"L", 0}, {"R", 0.5}};
  c.joints_per_leg = 5;
  c.xml = ModelXml(
      {.name = c.name,
       .joints = R"(damping="1" armature="0.03")",
       .actuators =
           R"(kp="180" kv="6" forcerange="-120 120" ctrlrange="-1.2 1.2")",
       .leg_joints = {"turn", "out", "hip", "knee", "ankle"},
       .body = std::format(
           R"(    <body name="body" pos="0 0 0.9">
      <freejoint name="root"/>
      <geom name="pelvis" type="ellipsoid" size="0.05 0.11 0.05" mass="3.5" {1}/>
      <geom name="spine" type="capsule" fromto="-0.03 0 0.05 -0.03 0 0.50" size="0.026" mass="3" {0}/>
      <geom name="ribs" type="capsule" fromto="0.02 0 0.30 0.02 0 0.46" size="0.03" mass="4" rgba=".30 .24 .22 1"/>
      <geom name="breastbone" type="capsule" fromto="0.09 0 0.26 0.07 0 0.46" size="0.012" {2} {1}/>
      <geom name="neck" type="capsule" fromto="-0.02 0 0.50 0 0 0.60" size="0.02" mass="0.2" {0}/>
      <geom name="skull" type="ellipsoid" size="0.095 0.075 0.09" pos="0.02 0 0.69" mass="1.2" {0}/>
      <geom name="jaw" type="ellipsoid" size="0.05 0.045 0.03" pos="0.06 0 0.61" {2} {1}/>
      <geom type="sphere" size="0.020" pos="0.10 0.032 0.70" {2} {3}/>
      <geom type="sphere" size="0.020" pos="0.10 -0.032 0.70" {2} {3}/>{4}{5}{6}{7}{8}
    </body>)",
           kBone, kDark, kLook, kEye, Ribs(), Arm(1), Arm(-1), Leg("L", 1),
           Leg("R", -1))},
      c.legs);
  c.standing_height = kHeight;
  c.low_height = 0.72;
  c.fallen_height = 0.5;
  c.foot_radius = 0.022;
  c.strength = 120;
  c.gait_hz = 1.25;
  c.swing_height = 0.09;
  c.fastest = {.forward = 1.2, .left = 0.3, .turn = 0.8};
  c.fastest_back = 0.4;
  c.easy = {.forward = 0.8, .left = 0.2, .turn = 0.6};
  c.easy_back = 0.3;
  c.arc = {.forward = 0.6, .turn = 0.5};
  c.speed_tolerance = 0.05;
  c.turn_weight = 2;
  c.view_distance = 3.5;
  c.view_height = 0.9;
  return c;
}

}  // namespace

const Creature& Skeleton() {
  static const absl::NoDestructor<Creature> creature(Build());
  return *creature;
}

}  // namespace nanommo
