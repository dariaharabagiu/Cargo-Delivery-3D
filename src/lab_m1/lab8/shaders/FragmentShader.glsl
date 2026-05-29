#version 330

// Input
in vec3 world_position;
in vec3 world_normal;

// Uniforms for light properties
uniform vec3 light_direction;
uniform vec3 light_position;
uniform vec3 eye_position;

uniform float material_kd;
uniform float material_ks;
uniform int material_shininess;

// TODO(student): Declare any other uniforms

uniform vec3 object_color;

uniform int is_spotlight;
uniform float cut_off_angle;

uniform int num_lights;
uniform vec3 point_light_pos[9];
uniform vec3 point_light_color[9];

// Output
layout(location = 0) out vec4 out_color;

// Functie pentru calculul contributiei unei lumini punctiforme
vec3 point_light_contribution(vec3 light_pos, vec3 light_color)
{
    vec3 N = normalize(world_normal);
    vec3 L = normalize(light_pos - world_position);
    vec3 V = normalize(eye_position - world_position);
    vec3 H = normalize(L + V);
    
    // Diffuse component
    float diffuse_light = material_kd * max(dot(N, L), 0.0);
    
    // Specular component (Blinn-Phong)
    float specular_light = 0.0;
    if (diffuse_light > 0)
    {
        specular_light = material_ks * pow(max(dot(N, H), 0.0), material_shininess);
    }
    
    // Atenuare cu distanta
    float distance = length(light_pos - world_position);
    float attenuation = 1.0 / (1.0 + 0.14 * distance + 0.07 * distance * distance);
    
    return light_color * (diffuse_light + specular_light) * attenuation;
}

void main()
{
    // TODO(student): Define ambient, diffuse and specular light components
    vec3 N = normalize(world_normal);
    vec3 L = normalize(light_position - world_position);
    vec3 V = normalize(eye_position - world_position);
    vec3 H = normalize(L + V);

    float ambient_light = 0.25;
    //float diffuse_light = 0;
    float diffuse_light = material_kd * max(dot(N, L), 0.0);
    float specular_light = 0;
    // It's important to distinguish between "reflection model" and
    // "shading method". In this shader, we are experimenting with the Phong
    // (1975) and Blinn-Phong (1977) reflection models, and we are using the
    // Phong (1975) shading method. Don't mix them up!
    if (diffuse_light > 0)
    {
    specular_light = material_ks * pow(max(dot(N, H), 0.0), material_shininess);
    }

    float light_contribution = diffuse_light + specular_light;

    // TODO(student): If (and only if) the light is a spotlight, we need to do
    // some additional things.
    if (is_spotlight == 1)
    {
        float cut_off_rad = radians(cut_off_angle);
        float spot_light = dot(-L, normalize(light_direction));
        float spot_light_limit = cos(cut_off_rad);
        
        if (spot_light > spot_light_limit)
        {
            // Atenuare patratica pentru spotlight
            float linear_att = (spot_light - spot_light_limit) / (1.0 - spot_light_limit);
            float light_att_factor = pow(linear_att, 2);
            light_contribution *= light_att_factor;
        }
        else
        {
            // In afara conului de lumina
            light_contribution = 0.0;
        }
    }

    // TODO(student): Compute the total light. You can just add the components
    // together, but if you're feeling extra fancy, you can add individual
    // colors to the light components. To do that, pick some vec3 colors that
    // you like, and multiply them with the respective light components.
    float total_light = ambient_light + light_contribution;

    // TODO(student): Write pixel out color
    //out_color = vec4(1);
    if (num_lights > 0)
    {
        vec3 extra_light = vec3(0.0);
        for (int i = 0; i < num_lights; i++)
        {
            extra_light += point_light_contribution(point_light_pos[i], point_light_color[i]);
        }
        // Adaugam contributia luminilor punctiforme
        out_color = vec4(object_color * total_light + extra_light * object_color, 1.0);
    }
    else
    {
        // Doar lumina principala
        out_color = vec4(object_color * total_light, 1.0);
    }

}
