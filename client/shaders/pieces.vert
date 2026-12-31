#version 330
in vec3 vertexPosition;
in vec3 vertexNormal;
in vec4 vertexColor;
in vec4 vertexTangent;
uniform mat4 mvp;
out vec3 normal;
out vec3 color;
// From 0 on a ridge of the ice to 1 at the corner across from it.
out float offRidge;
// How much light it gives off, how glossy it is, how much of it is left, and
// how clear it is.
out vec4 how;
out vec3 world;
out float depth;

void main() {
  normal = vertexNormal;
  color = vertexColor.rgb;
  offRidge = vertexColor.a;
  how = vertexTangent;
  world = vertexPosition;
  gl_Position = mvp * vec4(vertexPosition, 1.0);
  depth = gl_Position.w;
}
