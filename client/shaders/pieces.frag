#version 330
// The skills' ice, stones, leaves and petals, in the land's light.

in vec3 normal;
in vec3 color;
in float offRidge;
in vec4 how;
in vec3 world;
in float depth;
uniform vec3 sun;
uniform vec3 lightFrom;
uniform vec3 sunlight;
uniform vec3 ambient;
uniform vec3 skyTint;
uniform vec3 groundTint;
uniform vec3 bounce;
uniform vec3 fogColor;
uniform float fogNear;
uniform float fogFar;
uniform vec3 eye;
uniform mat4 lightSpace;
uniform highp sampler2DShadow shadowMap;
uniform float shadowStrength;
uniform float shadowDepth;
out vec4 pixel;

#include "lamps.glsl"
#define STYLE_CASTS
#include "style.glsl"

float Hash3(vec3 p) {
  p = fract(p * 0.1031);
  p += dot(p, p.zyx + 31.32);
  return fract((p.x + p.y) * p.z);
}

float Noise3(vec3 p) {
  vec3 i = floor(p);
  vec3 f = fract(p);
  f = f * f * (3.0 - 2.0 * f);
  return mix(mix(mix(Hash3(i), Hash3(i + vec3(1, 0, 0)), f.x),
                 mix(Hash3(i + vec3(0, 1, 0)), Hash3(i + vec3(1, 1, 0)), f.x),
                 f.y),
             mix(mix(Hash3(i + vec3(0, 0, 1)), Hash3(i + vec3(1, 0, 1)), f.x),
                 mix(Hash3(i + vec3(0, 1, 1)), Hash3(i + vec3(1, 1, 1)), f.x),
                 f.y),
             f.z);
}

void main() {
  // What the shadows of the land leave of the sun.
  vec3 sunny = sunlight * FlatCast(world);
  float ridgeWide = max(fwidth(offRidge), 1e-4);
  float hem = 0.0;
  if (how.z < 0.998) {
    float grain = 0.6 * Noise3(world * 7.0) + 0.4 * Noise3(world * 21.0);
    float over = grain - (1.08 - 1.16 * how.z);
    if (over < 0.0) {
      discard;
    }
    hem = 1.0 - smoothstep(0.0, 0.07, over);
  }
  vec3 facing = normalize(gl_FrontFacing ? normal : -normal);
  vec3 toward = normalize(sun);
  vec3 view = normalize(eye - world);
  float wrapped = clamp((dot(facing, lightFrom) + 0.25) / 1.25, 0.0, 1.0);
  float up = facing.y * 0.5 + 0.5;
  vec3 fill = ambient * mix(groundTint, skyTint, up) + bounce * (1.0 - up) +
              FlatGlow(Nearby(world, facing));
  // No darker than the ground around it is in the shade.
  vec3 lit = color * max(fill + sunny * wrapped, StyleShade());
  if (how.y > 0.0) {
    float edge = pow(1.0 - max(dot(facing, view), 0.0), 2.5);
    float gleam = pow(max(dot(reflect(-toward, facing), view), 0.0), 18.0);
    // Light that came in at the far side.
    float through = 0.35 + 0.65 * max(dot(-facing, toward), 0.0);
    vec3 clear = color * (0.85 * fill + sunny * (0.7 * wrapped * wrapped +
                                                 0.4 * through));
    lit = mix(lit, clear, how.y) +
          how.y * (color * edge * 0.55 * (ambient + 0.4 * sunny) +
                   sunny * gleam * 1.1);
  }
  // What shines goes out like paper that burns.
  lit = mix(lit, color * 2.4, how.x) + color * 3.0 * hem * min(how.x * 9.0, 1.0);
  float shows = 1.0;
  if (how.w > 0.0) {
    float edge = pow(1.0 - abs(dot(facing, view)), 2.2);
    float gleam = pow(max(dot(reflect(-toward, facing), view), 0.0), 40.0);
    // A ridge is about a pixel and a half wide, and cracks run inside the ice.
    // The deep color beside it shows it on pale ground.
    float ridge = 1.0 - smoothstep(0.4, 1.6, offRidge / ridgeWide);
    float flank = 1.0 - smoothstep(1.8, 4.2, offRidge / ridgeWide);
    float crack = 1.0 - smoothstep(
        0.0, 0.018, abs(Noise3(world * vec3(7.0, 2.2, 7.0)) - 0.5));
    vec3 pale = mix(color, vec3(1.0), 0.7) * (0.75 * ambient + 0.8 * sunny);
    vec3 deep = color * color * (0.75 * ambient + 0.6 * sunny);
    lit = mix(lit, deep, how.w * 0.85 * max(edge, flank));
    float white = clamp(0.95 * ridge + 0.4 * crack, 0.0, 1.0);
    lit = mix(lit, pale, how.w * white) + how.w * sunny * gleam;
    float body = gl_FrontFacing ? 0.2 : 0.1;
    // The far ridges show through the near walls, but fainter.
    float line = gl_FrontFacing ? 0.75 : 0.35;
    shows = mix(1.0,
                clamp(body + max(0.6 * edge, 0.5 * line * flank) +
                          line * ridge + 0.16 * crack + gleam,
                      0.0, 1.0),
                how.w);
  }
  float fog = clamp((depth - fogNear) / (fogFar - fogNear), 0.0, 1.0);
  pixel = vec4(mix(lit, fogColor, fog), shows);
}
