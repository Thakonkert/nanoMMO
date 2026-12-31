#include "client/figures/quest_scrolls.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <optional>
#include <span>
#include <vector>

#include <raymath.h>

#include "client/scenery/shapes.h"

namespace nanommo {

namespace {

// Meters. The name of the NPC is under the scroll.
constexpr float kOverHead = 0.78f;
constexpr float kFloats = 0.018f;
// Radians a second.
constexpr float kFloatPace = 1.3f;

// Of a scroll that is rolled up, in meters over its foot.
constexpr float kRolledMiddle = 0.31f;

// Seconds.
constexpr float kGlintLasts = 0.7f;
constexpr float kGlintEvery = 4.2f;
constexpr float kGlintSize = 0.15f;

// Of its light by day, which keeps it readable at night.
constexpr float kOwnLight = 0.27f;

constexpr Color kPaper{255, 232, 172, 255};
constexpr Color kPaperBack{250, 218, 146, 255};
constexpr Color kPaperInside{158, 104, 48, 255};
constexpr Color kPaperEdge{255, 243, 205, 255};
constexpr Color kGold{250, 158, 22, 255};
constexpr Color kGoldDark{206, 112, 16, 255};
constexpr Color kGoldDeep{196, 74, 14, 255};
constexpr Color kSignInk{176, 24, 18, 255};
constexpr Color kRibbon{190, 28, 32, 255};
constexpr Color kRibbonDark{140, 16, 26, 255};

// Meters. Half the width of a sheet, and its thickness, which is that of
// several turns.
constexpr float kHalf = 0.195f;
constexpr float kThick = 0.013f;
constexpr float kRod = 0.021f;
/// The gilt border along a side of a sheet.
constexpr float kBorder = 0.026f;
constexpr float kMargin = 0.016f;

constexpr int kStepsPerTurn = 14;

/// A sheet seen from its end, as a line in z and y. Its front is to the left of
/// the way it goes, and on the inside of a roll.
struct Profile {
  std::vector<Vector2> points;
  /// The points that hang between two rolls.
  std::size_t flat_from = 0;
  std::size_t flat_to = 0;

  Vector2 Normal(std::size_t i) const {
    const Vector2 from = points[i > 0 ? i - 1 : 0];
    const Vector2 to = points[std::min(i + 1, points.size() - 1)];
    const Vector2 way = Vector2Normalize(Vector2Subtract(to, from));
    return {-way.y, way.x};
  }
};

// Turns around `middle` from one angle to another, over radii that change
// evenly. 0 points to the front and a quarter turn up.
void Wind(Profile& profile, Vector2 middle, float from, float to, float first,
          float last) {
  const int steps = std::max(
      2, static_cast<int>(std::abs(to - from) / (2.0f * PI) * kStepsPerTurn));
  for (int i = 0; i <= steps; ++i) {
    const float share = static_cast<float>(i) / static_cast<float>(steps);
    const float angle = std::lerp(from, to, share);
    const float radius = std::lerp(first, last, share);
    profile.points.push_back({middle.x + radius * std::cos(angle),
                              middle.y + radius * std::sin(angle)});
  }
}

void AddQuad(std::vector<Face>& faces, const std::array<Vector3, 4>& corners,
             Vector3 inside, Color color) {
  AddFacing(faces, corners[0], corners[1], corners[2], inside, color);
  AddFacing(faces, corners[0], corners[2], corners[3], inside, color);
}

// Colors of the front and of the back between a point and the next. The shade
// is part of them, since a print has two tones for a whole roll.
std::array<Color, 2> PaintOf(const Profile& profile, std::size_t i) {
  if (i + 1 >= profile.flat_from && i < profile.flat_to) {
    const float share = static_cast<float>(i + 1 - profile.flat_from) /
                        static_cast<float>(profile.flat_to - profile.flat_from);
    const float under =
        1.0f - 0.32f * std::exp(-7.0f * share) - 0.16f * std::pow(share, 6.0f);
    return {Shade(kPaper, under), kPaperBack};
  }
  const Vector2 out = Vector2Negate(profile.Normal(i));
  const float lit = 0.85f * out.y + 0.4f * std::abs(out.x);
  return {kPaperInside, Shade(kPaper, 0.8f + 0.3f * std::max(lit, 0.0f))};
}

/// A line across a sheet, from its first point to its last.
struct Column {
  float x;
  /// Of the profile, around x's axis.
  float size = 1.0f;
  /// From here to the next column.
  bool gilt = false;
};

// Between its first column and its last one, which are its sides.
void AddSheet(std::vector<Face>& faces, const Profile& profile,
              std::span<const Column> columns) {
  const std::size_t last = columns.size() - 1;
  // The sides of old paper are uneven.
  const auto across = [&](std::size_t i, std::size_t k) {
    if (k != 0 && k != last) {
      return columns[k].x;
    }
    const float side = k == 0 ? -1.0f : 1.0f;
    const auto along = static_cast<float>(i);
    return columns[k].x +
           side * (0.005f * std::sin(1.9f * along + 2.0f * side) +
                   0.004f * std::sin(5.1f * along - side));
  };
  const auto at = [&](std::size_t i, std::size_t k, float off) {
    const Vector2 point = Vector2Scale(profile.points[i], columns[k].size);
    const Vector2 normal = profile.Normal(i);
    return Vector3{across(i, k), point.y + off * normal.y,
                   point.x + off * normal.x};
  };
  constexpr float kUp = 0.5f * kThick;
  for (std::size_t i = 0; i + 1 < profile.points.size(); ++i) {
    const std::array<Color, 2> colors = PaintOf(profile, i);
    for (std::size_t k = 0; k < last; ++k) {
      for (const int side : {0, 1}) {
        const float off = side == 0 ? kUp : -kUp;
        AddQuad(faces,
                {at(i, k, off), at(i, k + 1, off), at(i + 1, k + 1, off),
                 at(i + 1, k, off)},
                at(i, k, 0.0f), columns[k].gilt ? kGold : colors.at(side));
      }
    }
    for (const std::size_t k : {std::size_t{0}, last}) {
      AddQuad(faces,
              {at(i, k, kUp), at(i + 1, k, kUp), at(i + 1, k, -kUp),
               at(i, k, -kUp)},
              at(i, k == 0 ? 1 : last - 1, 0.0f), kPaperEdge);
    }
  }
  for (const std::size_t end : {std::size_t{0}, profile.points.size() - 1}) {
    const std::size_t inward = end == 0 ? 1 : end - 1;
    for (std::size_t k = 0; k < last; ++k) {
      AddQuad(faces,
              {at(end, k, kUp), at(end, k + 1, kUp), at(end, k + 1, -kUp),
               at(end, k, -kUp)},
              at(inward, k, 0.0f), kPaperEdge);
    }
  }
}

// Gilt, with a turned knob past either end of the sheet.
void AddRod(std::vector<Face>& faces, Vector2 middle, float half) {
  constexpr std::array<float, 9> kKnob = {0.9f, 1.9f, 1.9f, 1.0f, 1.7f,
                                          2.3f, 2.1f, 1.1f, 0.3f};
  constexpr float kKnobLong = 0.105f;
  constexpr int kSides = 10;
  const auto on = [&](float x) { return Vector3{x, middle.y, middle.x}; };
  const std::array<float, 2> rod = {kRod, kRod};
  AddTurned(faces, on(-half - 0.012f), on(half + 0.012f), rod, kSides,
            {0.0f, 1.0f, 0.0f}, 1.0f, kGoldDark);
  std::array<float, kKnob.size()> radii{};
  for (std::size_t i = 0; i < radii.size(); ++i) {
    radii[i] = kRod * kKnob[i];
  }
  for (const float side : {-1.0f, 1.0f}) {
    const float from = side * (half + 0.01f);
    AddTurned(faces, on(from), on(from + side * kKnobLong), radii, kSides,
              {0.0f, 1.0f, 0.0f}, 1.0f, kGold);
  }
}

/// A stroke of a broad pen, in the plane of the sign, with its width at each
/// point.
struct Stroke3 {
  Vector2 at;
  float wide;
};

/// The place on a sheet, for a place in the plane of the sign and a height over
/// the sheet.
using Onto = std::function<Vector3(Vector2 at, float off)>;

void AddStroke(std::vector<Face>& faces, const std::vector<Stroke3>& stroke,
               const Onto& onto, Color color) {
  constexpr float kRaised = 0.012f;
  const auto side = [&](std::size_t i, float way) {
    const Vector2 from = stroke[i > 0 ? i - 1 : 0].at;
    const Vector2 to = stroke[std::min(i + 1, stroke.size() - 1)].at;
    const Vector2 along = Vector2Normalize(Vector2Subtract(to, from));
    const float half = 0.5f * way * stroke[i].wide;
    return Vector2{stroke[i].at.x - half * along.y,
                   stroke[i].at.y + half * along.x};
  };
  for (std::size_t i = 0; i + 1 < stroke.size(); ++i) {
    const std::array<Vector2, 4> outline = {side(i, 1.0f), side(i + 1, 1.0f),
                                            side(i + 1, -1.0f), side(i, -1.0f)};
    const Vector2 middle = Vector2Lerp(stroke[i].at, stroke[i + 1].at, 0.5f);
    std::array<Vector3, 4> top{};
    std::array<Vector3, 4> foot{};
    for (std::size_t k = 0; k < 4; ++k) {
      top[k] = onto(outline[k], kRaised);
      foot[k] = onto(outline[k], -kRaised);
    }
    const Vector3 inside = onto(middle, 0.0f);
    AddQuad(faces, top, inside, color);
    AddQuad(faces, {top[0], top[1], foot[1], foot[0]}, inside, color);
    AddQuad(faces, {top[2], top[3], foot[3], foot[2]}, inside, color);
  }
}

// The dot of a sign, as a pen sets it down on its corner.
std::vector<Stroke3> DotOf(float tall) {
  return {{{0.0f, 0.19f * tall}, 0.004f},
          {{0.0f, 0.095f * tall}, 0.2f * tall},
          {{0.0f, 0.0f}, 0.004f}};
}

// `tall` meters, from y = 0 up.
std::vector<std::vector<Stroke3>> Question(float tall) {
  std::vector<Stroke3> hook;
  constexpr int kSteps = 11;
  for (int i = 0; i <= kSteps; ++i) {
    const float share = static_cast<float>(i) / kSteps;
    // Clockwise from the left, over the top and in under the bow.
    const float angle = std::lerp(1.02f * PI, -0.42f * PI, share);
    hook.push_back({{tall * 0.235f * std::cos(angle),
                     tall * (0.745f + 0.215f * std::sin(angle))},
                    tall * (0.09f + 0.1f * std::sin(PI * share))});
  }
  hook.push_back({{0.0f, 0.4f * tall}, 0.13f * tall});
  hook.push_back({{0.0f, 0.27f * tall}, 0.07f * tall});
  return {hook, DotOf(tall)};
}

void AddSign(std::vector<Face>& faces,
             const std::vector<std::vector<Stroke3>>& sign, const Onto& onto,
             Color color) {
  for (const std::vector<Stroke3>& stroke : sign) {
    AddStroke(faces, stroke, onto, color);
  }
}

// Meters, of a scroll that is rolled up. Half its length, the radius of either
// roll at its ends, and from the middle to the axis of a roll.
constexpr float kRolledHalf = 0.31f;
constexpr float kRoll = 0.052f;
constexpr float kApart = 0.054f;

// The tie draws the rolls together, and they widen toward their ends.
float SizeAt(float x) {
  constexpr float kTied = 0.66f;
  const float share = std::min(std::abs(x) / kRolledHalf, 1.0f);
  return std::lerp(kTied, 1.0f, std::pow(share, 0.75f));
}

/// Around both rolls at once, in meters over their paper.
struct Hoop {
  float x;
  float over;
  /// From here to the next one.
  Color color;
};

void AddCuff(std::vector<Face>& faces, std::span<const Hoop> hoops) {
  constexpr int kSides = 16;
  const auto at = [&](const Hoop& hoop, int k) {
    // Half of them go around the upper roll.
    const float turn = 2.0f * PI * (static_cast<float>(k % kSides) + 0.5f) /
                       static_cast<float>(kSides);
    const float axis = std::sin(turn) > 0.0f ? kApart : -kApart;
    const float size = SizeAt(hoop.x);
    const float radius = size * kRoll + 0.5f * kThick + hoop.over;
    return Vector3{hoop.x, size * axis + radius * std::sin(turn),
                   radius * std::cos(turn)};
  };
  for (std::size_t i = 0; i + 1 < hoops.size(); ++i) {
    const Vector3 inside{0.5f * (hoops.front().x + hoops.back().x), 0.0f, 0.0f};
    for (int k = 0; k < kSides; ++k) {
      const std::array<Vector3, 4> corners = {
          at(hoops[i], k), at(hoops[i], k + 1), at(hoops[i + 1], k + 1),
          at(hoops[i + 1], k)};
      const float up = std::sin(2.0f * PI * (static_cast<float>(k) + 1.0f) /
                                static_cast<float>(kSides));
      AddQuad(faces, corners, inside, Shade(hoops[i].color, 0.9f + 0.18f * up));
    }
  }
}

// A stone cut to a point, on the front or on the back of a cuff.
void AddLozenge(std::vector<Face>& faces, Vector3 middle, Vector2 half,
                float high, Color color) {
  const Vector3 inside = Vector3Subtract(middle, {0.0f, 0.0f, high});
  const Vector3 top = Vector3Add(middle, {0.0f, 0.0f, high});
  const std::array<Vector3, 4> rim = {
      Vector3Add(middle, {half.x, 0.0f, 0.0f}),
      Vector3Add(middle, {0.0f, half.y, 0.0f}),
      Vector3Add(middle, {-half.x, 0.0f, 0.0f}),
      Vector3Add(middle, {0.0f, -half.y, 0.0f})};
  for (std::size_t k = 0; k < rim.size(); ++k) {
    AddFacing(faces, rim.at(k), rim.at((k + 1) % rim.size()), top, inside,
              Shade(color, k < 2 ? 1.15f : 0.85f));
  }
}

}  // namespace

std::vector<Face> ClosedScroll() {
  constexpr float kTurns = 1.6f;
  Profile sheet;
  Wind(sheet, {0.0f, kApart}, PI - 2.0f * PI * kTurns, PI, 0.45f * kRoll,
       kRoll);
  Wind(sheet, {0.0f, -kApart}, PI, PI + 2.0f * PI * kTurns, kRoll,
       0.45f * kRoll);
  std::vector<Column> columns;
  constexpr int kColumns = 10;
  for (int k = 0; k <= kColumns; ++k) {
    const float x =
        kRolledHalf * (2.0f * static_cast<float>(k) / kColumns - 1.0f);
    columns.push_back({.x = x, .size = SizeAt(x)});
  }
  std::vector<Face> faces;
  AddSheet(faces, sheet, columns);

  constexpr float kTie = 0.034f;
  const std::array<Hoop, 4> tie = {{{-kTie, 0.0f, kRibbonDark},
                                    {-0.8f * kTie, 0.012f, kRibbon},
                                    {0.8f * kTie, 0.012f, kRibbonDark},
                                    {kTie, 0.0f, kRibbonDark}}};
  AddCuff(faces, tie);
  for (const float side : {-1.0f, 1.0f}) {
    const float end = side * kRolledHalf;
    const std::array<Hoop, 6> cuff = {{{end - side * 0.108f, 0.0f, kGold},
                                       {end - side * 0.106f, 0.012f, kGold},
                                       {end - side * 0.09f, 0.012f, kGoldDark},
                                       {end - side * 0.014f, 0.012f, kGold},
                                       {end + side * 0.002f, 0.012f, kGold},
                                       {end + side * 0.002f, -0.004f, kGold}}};
    AddCuff(faces, cuff);
  }
  for (const float face : {-1.0f, 1.0f}) {
    for (const float side : {-1.0f, 1.0f}) {
      AddLozenge(faces,
                 {side * (kRolledHalf - 0.053f), 0.0f, face * (kRoll + 0.017f)},
                 {0.03f, 0.05f}, face * 0.009f, kGoldDeep);
    }
    // The knot of the tie.
    AddLozenge(faces, {0.0f, 0.0f, face * kRoll}, {0.042f, 0.034f},
               face * 0.022f, kRibbon);
  }
  for (Face& face : faces) {
    for (Vector3 Face::*corner : {&Face::a, &Face::b, &Face::c}) {
      (face.*corner).y += kRolledMiddle;
    }
  }
  return faces;
}

std::vector<Face> OpenScroll() {
  constexpr float kOuter = 0.06f;
  constexpr float kInner = 0.025f;
  constexpr float kTurns = 1.75f;
  constexpr float kTop = kScrollTall - kOuter - kThick;
  constexpr float kFoot = kOuter + kThick;
  constexpr int kRows = 12;
  const auto hangs = [](float share) {
    return -kOuter - 0.03f * std::sin(PI * share) +
           0.02f * std::sin(2.0f * PI * share);
  };
  Profile sheet;
  Wind(sheet, {0.0f, kTop}, PI - 2.0f * PI * kTurns, PI, kInner, kOuter);
  sheet.flat_from = sheet.points.size();
  for (int row = 1; row < kRows; ++row) {
    const float share = static_cast<float>(row) / kRows;
    sheet.points.push_back({hangs(share), std::lerp(kTop, kFoot, share)});
  }
  sheet.flat_to = sheet.points.size();
  Wind(sheet, {0.0f, kFoot}, PI, PI + 2.0f * PI * kTurns, kOuter, kInner);

  std::vector<Face> faces;
  constexpr float kGilt = kHalf - kMargin;
  AddSheet(faces, sheet,
           std::array<Column, 6>{{{.x = -kHalf},
                                  {.x = -kGilt, .gilt = true},
                                  {.x = kBorder - kGilt},
                                  {.x = kGilt - kBorder, .gilt = true},
                                  {.x = kGilt},
                                  {.x = kHalf}}});
  AddRod(faces, {0.0f, kTop}, kHalf);
  AddRod(faces, {0.0f, kFoot}, kHalf);
  constexpr float kSign = 0.35f;
  for (const float side : {-1.0f, 1.0f}) {
    AddSign(
        faces, Question(kSign),
        [&](Vector2 at, float raised) {
          const float y = at.y + 0.5f * (kScrollTall - kSign);
          const float share = (kTop - y) / (kTop - kFoot);
          return Vector3{side * at.x, y,
                         hangs(share) + side * (0.5f * kThick + raised)};
        },
        kSignInk);
  }
  return faces;
}

std::vector<QuestScroll> ScrollsOver(const std::vector<Figure>& figures,
                                     float seconds) {
  std::vector<QuestScroll> scrolls;
  for (const Figure& figure : figures) {
    if (!figure.npc || (figure.mark != '!' && figure.mark != '?')) {
      continue;
    }
    // Each at a different moment.
    const float now = seconds + 2.1f * static_cast<float>(figure.id % 16);
    const float glint = std::fmod(now, kGlintEvery) / kGlintLasts;
    Vector3 at = figure.position;
    at.y += HeightOf(figure) + kOverHead + kFloats * std::sin(kFloatPace * now);
    scrolls.push_back({.at = at,
                       .yaw = figure.bearing,
                       .open = figure.mark == '?',
                       .glint = glint < 1.0f ? glint : -1.0f});
  }
  return scrolls;
}

FlameRing FireAround(const QuestScroll& scroll) {
  return {.at = {scroll.at.x, scroll.at.y + kRolledMiddle, scroll.at.z},
          .foot = {kRolledHalf + 0.05f, 0.8f * kRolledHalf},
          .tall = 0.3f,
          .color = {255, 184, 56, 255}};
}

QuestScrolls::QuestScrolls(Shader shader)
    : program_(shader),
      closed_(UploadFaces(ClosedScroll())),
      open_(UploadFaces(OpenScroll())) {}

QuestScrolls::~QuestScrolls() {
  UnloadMesh(closed_);
  UnloadMesh(open_);
}

MeshPass::Work QuestScrolls::Draw(const std::vector<QuestScroll>& scrolls,
                                  const Filter& shown) const {
  std::optional<MeshPass> pass;
  for (const QuestScroll& scroll : scrolls) {
    if (!shown(scroll.at)) {
      continue;
    }
    if (!pass) {
      pass.emplace(program_);
      pass->Light(kOwnLight);
    }
    pass->Place(
        MatrixMultiply(MatrixRotateY(scroll.yaw),
                       MatrixTranslate(scroll.at.x, scroll.at.y, scroll.at.z)));
    pass->Draw(scroll.open ? open_ : closed_);
  }
  if (!pass) {
    return {};
  }
  pass->Light(0.0f);
  return pass->work();
}

MeshPass::Work QuestScrolls::DrawGlints(const std::vector<QuestScroll>& scrolls,
                                        const Camera3D& camera,
                                        const Filter& shown) const {
  std::optional<MeshPass> pass;
  for (const QuestScroll& scroll : scrolls) {
    if (scroll.glint < 0.0f || !shown(scroll.at)) {
      continue;
    }
    if (!pass) {
      pass.emplace(program_);
    }
    // Along the upper rod, or along the roll.
    const float across = std::lerp(-0.24f, 0.24f, scroll.glint);
    const float up = scroll.open ? kScrollTall - 0.02f : kRolledMiddle + 0.09f;
    const Vector3 over{scroll.at.x + across * std::cos(scroll.yaw),
                       scroll.at.y + up,
                       scroll.at.z - across * std::sin(scroll.yaw)};
    glint_.Draw(*pass, over, camera, scroll.glint, kGlintSize);
  }
  return pass ? pass->work() : MeshPass::Work{};
}

}  // namespace nanommo
