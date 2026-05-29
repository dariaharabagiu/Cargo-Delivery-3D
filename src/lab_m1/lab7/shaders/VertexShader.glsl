#version 330

// Input
layout(location = 0) in vec3 v_position;
layout(location = 1) in vec3 v_normal;
layout(location = 2) in vec2 v_texture_coord;

// Uniform properties
uniform mat4 Model;
uniform mat4 View;
uniform mat4 Projection;

// Uniforms for light properties
uniform vec3 light_position;
uniform vec3 eye_position;
uniform float material_kd;
uniform float material_ks;
uniform int material_shininess;

uniform vec3 object_color;

// Output value to fragment shader
flat out vec3 color;


void main()
{
    // TODO(student): Compute world space vectors
    vec4 world_position = Model * vec4(v_position, 1.0);
    vec3 N = normalize(mat3(transpose(inverse(Model))) * v_normal);
    vec3 L = normalize(light_position - world_position.xyz);
    vec3 V = normalize(eye_position - world_position.xyz);

    // TODO(student): Define ambient light component
    //float ambient_light = 0.25;
    float ambient_light_intensity = 0.2;
    vec3 ambient_color = ambient_light_intensity * object_color;

    float distance = length(light_position - world_position.xyz);
    float k = 1.0;
    float l = 0.7;
    float q = 1.8;
    float attenuation = 1.0 / (k + l * distance + q * distance * distance);

    vec3 light_source_color = vec3(1.0);

    // TODO(student): Compute diffuse light component
    //float diffuse_light = material_kd * max(dot(world_norm, L), 0.0);
    float diff_factor = max(dot(N, L), 0.0);
    vec3 diffuse_color = material_kd * diff_factor * object_color;

    // TODO(student): Compute specular light component
    //float specular_light = 0.0;
    float spec_factor = 0.0;

    if (diff_factor > 0.0)
    {
        vec3 H = normalize(L + V);
        spec_factor = pow(max(dot(N, H), 0.0), material_shininess);
    }

    vec3 specular_color = material_ks * spec_factor * light_source_color;

    vec3 components = diffuse_color + specular_color;

    // It's important to distinguish between "reflection model" and
    // "shading method". In this shader, we are experimenting with the Phong
    // (1975) and Blinn-Phong (1977) reflection models, and we are using the
    // Gouraud (1971) shading method. There is also the Phong (1975) shading
    // method, which we'll use in the future. Don't mix them up!
  

    // TODO(student): Compute light
    //float light = ambient_light + diffuse_light + specular_light;
    vec3 final_light = attenuation * light_source_color * components;

    // TODO(student): Send color light output to fragment shader
    color = ambient_color + final_light;

    gl_Position = Projection * View * Model * vec4(v_position, 1.0);
}
