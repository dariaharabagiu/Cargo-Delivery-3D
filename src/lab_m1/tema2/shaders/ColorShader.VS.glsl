#version 330

layout(location = 0) in vec3 v_position;
layout(location = 1) in vec3 v_normal; // Normala obiectului

uniform mat4 Model;
uniform mat4 View;
uniform mat4 Projection;

out vec3 world_normal;

void main() {
    world_normal = normalize(mat3(Model) * v_normal);
    gl_Position = Projection * View * Model * vec4(v_position, 1.0);
}