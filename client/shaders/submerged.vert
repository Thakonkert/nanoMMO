#version 330
// Figures under water, seen from over it. A corner keeps its place in the
// picture, with a wobble, and takes the depth of the surface over it, for what
// stands before the water to hide it.

in vec3 vertexPosition;
in vec3 vertexNormal;
in vec4 vertexColor;
uniform mat4 mvp;
uniform vec3 eye;
uniform float seconds;
// In meters, the waves' and the liquid's.
uniform float height;
out vec3 world;
out vec3 normal;
out vec3 own;
// In meters, how far under the surface.
out float under;

#include "instances.glsl"

// In meters, how far before the surface the nearest parts are drawn, and how
// far behind it a part is drawn a third as far before it. The parts of a
// figure hide one another in their order by this.
const float kBefore = 0.08;
const float kFades = 3.0;

void main() {
  Placed place = InstancePlace();
  world = PlaceAt(place, vertexPosition);
  normal = PlaceNormal(place, PlaceSize(place), vertexNormal);
  own = vertexColor.rgb * InstanceTexel(0).rgb;
  vec3 seen = world;
  vec3 water = InstanceTexel(3).xyz;
  under = dot(water, vec3(world.x, 1.0, world.z)) - world.y;
  float sway = 0.07 * clamp(under, 0.0, 1.5);
  seen.xz += sway * vec2(sin(world.z * 3.1 + seconds * 2.1),
                         sin(world.x * 2.7 - seconds * 1.7));
  gl_Position = mvp * vec4(seen, 1.0);
  float share = clamp((height - eye.y) / min(seen.y - eye.y, -0.01), 0.0, 1.0);
  float away = max(distance(eye, seen), 0.01);
  share -= kBefore * exp(-(1.0 - share) * away / kFades) / away;
  vec4 surface = mvp * vec4(mix(eye, seen, max(share, 0.0)), 1.0);
  gl_Position.z = surface.z / surface.w * gl_Position.w;
}
