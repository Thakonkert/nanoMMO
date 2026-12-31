// What lamps, fires and spells add at a place, read from the light map around
// the camera (glow.frag).
uniform highp sampler2D glowColor;
uniform highp sampler2D glowFrom;
// The middle on the ground and one over the side, or 0 without lights.
uniform vec3 glowPlace;

vec3 Nearby(vec3 at, vec3 facing) {
  if (glowPlace.z <= 0.0) {
    return vec3(0.0);
  }
  vec2 spot = (at.xz - glowPlace.xy) * glowPlace.z + 0.5;
  vec4 from = textureLod(glowFrom, spot, 0.0);
  if (from.w < 1e-4) {
    return vec3(0.0);
  }
  vec3 apart = from.xyz / from.w - vec3(0.0, at.y, 0.0);
  float turned = dot(facing, apart / max(length(apart), 0.001)) * 0.6 + 0.4;
  float off = max(abs(apart.y) - 1.5, 0.0);
  vec2 edge = abs(spot - 0.5);
  vec4 lamps = textureLod(glowColor, spot, 0.0);
  float most = max(lamps.r, max(lamps.g, lamps.b));
  // Without what is for the figures alone.
  vec3 glow = lamps.rgb * (1.0 - clamp(lamps.a / max(most, 1e-4) - 1.0, 0.0, 1.0));
  return glow / (1.0 + 0.4 * max(glow.r, max(glow.g, glow.b))) *
         max(turned, 0.0) *
         exp(-off * off / 14.0) *
         (1.0 - smoothstep(0.44, 0.5, max(edge.x, edge.y)));
}
