#ifndef NANOMMO_CLIENT_FIGURES_FINGERS_H_
#define NANOMMO_CLIENT_FIGURES_FINGERS_H_

#include <array>
#include <vector>

#include <raylib.h>

#include "common/content/figures.pb.h"

namespace nanommo {

/// Bones of a hand, or -1 for a rig without them.
///
/// ```
///   LeftHand --- LeftFingers --- LeftFingertips
///         \----- LeftThumb
/// ```
struct HandBones {
  int hand = -1;
  int fingers = -1;
  int tips = -1;
  int thumb = -1;
};

/// Right, then left.
std::array<HandBones, 2> FindHands(const Model& model);

/// Binds the parts on a hand, such as those of a glove, to the bones of the
/// fingers by how far they are from the wrist. The parts stay in their places.
std::vector<figures::Part> OntoFingers(const Model& model,
                                       std::vector<figures::Part> parts,
                                       float metre);

/// Bends the fingers of the right (0) or the left hand (1) from where the hand
/// is, and works out their matrices. At ease at a `grip` of 0, and round
/// something held at 1.
void Curl(const HandBones& bones, int hand, float grip, Model& model);

}  // namespace nanommo

#endif  // NANOMMO_CLIENT_FIGURES_FINGERS_H_
