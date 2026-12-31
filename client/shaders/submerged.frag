#version 330
// A figure's own colors in light and shade, less what the liquid takes of them.
// Blended over the sea, which shows through more the deeper a part is.

in vec3 world;
in vec3 normal;
in vec3 own;
in float under;
// Of red, green and blue, how much goes in a meter of the liquid, as the
// exponent.
uniform vec3 taken;
// In meters, how far down a part shows a third as well as at the surface.
uniform float clear;
out vec4 pixel;

#include "style.glsl"

// In meters, added to the depth, since a wave covers what is at the surface.
const float kWave = 0.45;
const float kMost = 0.78;

void main() {
  if (under < 0.0) {
    discard;
  }
  vec3 light = own * styleLight;
  vec3 shade = own * StyleShade();
  if (Printed()) {
    PrintInks(own, stylePrint.y, light, shade);
  }
  float lit = smoothstep(-0.02, 0.02, dot(normalize(normal), styleFrom));
  pixel = vec4(mix(shade, light, lit) * exp(-(under + kWave) * taken),
               kMost * exp(-under / clear));
}
