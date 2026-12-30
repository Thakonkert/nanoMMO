#version 330
// Corruption cells. Flat black in three values, with pale lines a fixed number
// of pixels wide where a face ends.

in vec3 normal;
in vec3 world;
in vec2 face;
in vec2 extent;
in float depth;
flat in vec4 color;
flat in float dice;
uniform vec3 hairline;
uniform vec3 eye;
uniform vec3 sun;
uniform vec3 sunlight;
uniform vec3 ambient;
uniform vec3 fogColor;
uniform float fogNear;
uniform float fogFar;
out vec4 pixel;

#include "style.glsl"

// Three bits of kind over four of edges, in the alpha of the color.
const int kLit = 1;
const float kPixels = 1.3;
const vec3 kTop = vec3(0.170, 0.165, 0.240);
const vec3 kSunny = vec3(0.120, 0.115, 0.176);
const vec3 kShaded = vec3(0.078, 0.073, 0.120);
const vec3 kLine = vec3(0.480, 0.490, 0.660);

void main() {
  int bits = int(color.a * 255.0 + 0.5);
  int kind = bits / 16;
  int edges = bits - 16 * kind;
  vec3 facing = normalize(normal);
  // From the right, left, top and bottom edge of the face, in pixels.
  vec2 wide = max(fwidth(face), vec2(1e-6));
  vec2 high = (extent - face) / wide;
  vec2 low = (extent + face) / wide;
  float line = 1e6;
  line = (edges & 1) != 0 ? min(line, high.x) : line;
  line = (edges & 2) != 0 ? min(line, low.x) : line;
  line = (edges & 4) != 0 ? min(line, high.y) : line;
  line = (edges & 8) != 0 ? min(line, low.y) : line;
  // None on a face of a few pixels, which the lines would fill.
  float across = min(extent.x / wide.x, extent.y / wide.y);
  float drawn = 1.0 - smoothstep(kPixels - 0.5, kPixels + 0.5, line);
  drawn *= smoothstep(4.0, 10.0, across);
  vec3 tone = facing.y > 0.6                 ? kTop
              : dot(facing.xz, sun.xz) > 0.0 ? kSunny
                                                   : kShaded;
  tone *= 0.86 + 0.28 * step(0.5, dice);
  tone = mix(tone, kLine, drawn);
  // As dark as the night round it.
  vec3 shown = tone * clamp(dot(ambient + sunlight, vec3(0.5)), 0.35, 1.0);
  shown = kind == kLit ? hairline * color.rgb : shown;
  float fog = clamp((depth - fogNear) / (fogFar - fogNear), 0.0, 1.0);
  fog = FlatFog(fog, world.y, depth);
  pixel = vec4(mix(shown, fogColor, fog), kGrassMark);
}
