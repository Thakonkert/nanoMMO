// The wind over the lands, from Breeze in breeze.h. A gust is a patch some 20 m
// across that runs with the wind, and grass, plants and crowns bow as it
// passes.

// The way it blows, and from 0 to 1, how hard.
uniform vec3 wind;
// In meters, how far the gusts have run.
uniform vec2 drift;

// In meters, after which they repeat. Breeze::kRepeats is the same.
const float kGustsRepeat = 1152.0;

float GustDice(vec2 cell) {
  vec3 p = fract(vec3(cell.xyx) * vec3(0.1031, 0.1030, 0.0973));
  p += dot(p, p.yzx + 33.33);
  return fract((p.x + p.y) * p.z);
}

// From 0 between the gusts to 1 in one, at a place on the ground. Value noise
// in cells of 18 m, bent by waves, which leaves no straight side on a gust.
float Gust(vec2 at) {
  const float kCells = 64.0;
  const vec2 kBends = vec2(41.0, 55.0) * 6.2831853 / kGustsRepeat;
  vec2 from = at - drift;
  from += 3.2 * sin(kBends * from.yx);
  vec2 cell = from * (kCells / kGustsRepeat);
  vec2 i = floor(cell);
  vec2 f = cell - i;
  f = f * f * (3.0 - 2.0 * f);
  vec2 here = mod(i, kCells);
  vec2 next = mod(i + 1.0, kCells);
  float noise =
      mix(mix(GustDice(here), GustDice(vec2(next.x, here.y)), f.x),
          mix(GustDice(vec2(here.x, next.y)), GustDice(next), f.x), f.y);
  return smoothstep(0.42, 0.8, noise);
}
