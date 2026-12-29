#version 330
// A cumulus over the land or low over the sea, in two tones.

in vec3 world;
in vec3 corner;
in vec3 puffed;
uniform vec3 eye;
uniform vec3 sun;
uniform vec3 clouds;
// From below, by a low sun or by lava.
uniform vec3 under;
uniform vec3 horizon;
uniform float fadeNear;
uniform float fadeFar;
out vec4 pixel;

#include "wires.glsl"
#include "style.glsl"

// Alpha that keeps the lines of finish.glsl off, as the banks have none.
const float kUnlined = 0.25;

void main() {
  vec3 color = FlatCloud(horizon, clouds, under, puffed,
                         normalize(eye - world), normalize(sun));
  float far = smoothstep(fadeNear, fadeFar, length(world.xz - eye.xz));
  pixel = vec4(Wired(mix(color, horizon, far), clouds, corner,
                     Behind(world.xz), far),
               kUnlined);
}
