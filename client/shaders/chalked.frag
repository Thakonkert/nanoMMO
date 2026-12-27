#version 330
// Turns a print on paper into chalk on a dark ground. Shades between the ink
// and the paper are swapped, and the other colors stay. Lengths are in pixels
// from the top left of the frame.

in vec2 fragTexCoord;
in vec4 fragColor;
uniform sampler2D texture0;
// 1 to leave the paper out, 0 to draw it dark.
uniform float bare;
// Height of the frame.
uniform float tall;
// Left, top, right and bottom of the map, and how far in it fades there.
uniform vec4 box;
uniform vec4 fade;
// Left, top, right and bottom of the text that the map fades around.
uniform vec4 text;
uniform float around;
out vec4 pixel;

const vec3 kInk = vec3(0.086, 0.067, 0.055);
const vec3 kPaper = vec3(0.898, 0.839, 0.710);
const vec3 kSoot = vec3(0.086, 0.067, 0.059);
const vec3 kChalk = vec3(0.925, 0.878, 0.78);

float Shown(vec2 at) {
  vec4 inside = vec4(at - box.xy, box.zw - at) / max(fade, vec4(1.0));
  vec4 sides = smoothstep(0.0, 1.0, inside);
  float off = length(max(max(text.xy - at, at - text.zw), 0.0));
  return sides.x * sides.y * sides.z * sides.w *
         smoothstep(0.0, 1.0, off / max(around, 1.0));
}

// Texels to a pixel.
float Shrunk() {
  vec2 size = vec2(textureSize(texture0, 0));
  return length(dFdx(fragTexCoord * size));
}

void main() {
  vec4 color = texture(texture0, fragTexCoord) * fragColor;
  vec3 range = kPaper - kInk;
  float paper = clamp(dot(color.rgb - kInk, range) / dot(range, range), 0.0,
                      1.0);
  float hue = smoothstep(0.1, 0.25,
                         distance(color.rgb, kInk + paper * range));
  vec3 drawn = mix(mix(kChalk, kSoot, paper), color.rgb, hue);
  // The mipmaps thin the lines out from afar, where they get weight back.
  float line = 1.0 - pow(min(paper, 1.0 - hue),
                         clamp(Shrunk() / 2.5, 1.0, 5.0));
  pixel = vec4(drawn, color.a * mix(1.0, line, bare) *
                          Shown(vec2(gl_FragCoord.x, tall - gl_FragCoord.y)));
}
