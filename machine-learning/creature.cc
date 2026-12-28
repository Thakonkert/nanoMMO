#include "machine-learning/creature.h"

#include <format>
#include <string>
#include <string_view>
#include <vector>

namespace nanommo {

const Creature* FindCreature(std::string_view name) {
  for (const Creature* creature : {&Spider(), &BoneHound(), &Skeleton()}) {
    if (creature->name == name) return creature;
  }
  return nullptr;
}

std::string ModelXml(const ModelParts& parts,
                     const std::vector<CreatureLeg>& legs) {
  std::string actuators;
  std::string sensors;
  for (const CreatureLeg& leg : legs) {
    for (std::string_view joint : parts.leg_joints) {
      actuators += std::format(R"(<position joint="{}_{}" {}/>)", leg.name,
                               joint, parts.actuators);
    }
    sensors +=
        std::format(R"(<touch name="{0}_touch" site="{0}_tip"/>)", leg.name);
  }
  return std::format(R"(<mujoco model="{0}">
  <compiler angle="degree"/>
  <option timestep="0.005" integrator="implicitfast"/>
  <default>
    <joint {1} limited="true"/>
    <geom contype="0" conaffinity="1" friction="1.0 0.02 0.01" condim="3"/>
  </default>
  <asset>
    <hfield name="terrain" nrow="{2}" ncol="{2}" size="{3:.1f} {3:.1f} 0.1 0.05"/>
  </asset>
  <worldbody>
    <geom name="terrain" type="hfield" hfield="terrain" contype="1" conaffinity="0"/>
{4}
  </worldbody>
  <actuator>{5}</actuator>
  <sensor>{6}</sensor>
</mujoco>
)",
                     parts.name, parts.joints, kGroundSamples, kGroundSize,
                     parts.body, actuators, sensors);
}

}  // namespace nanommo
