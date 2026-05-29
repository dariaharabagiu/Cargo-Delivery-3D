#version 330

uniform vec3 object_color;
uniform float time_factor; // Factor de timp intre 0.0 si 1.0 pentru degradarea culorii
uniform int is_central_station;

in vec3 world_normal;

layout(location = 0) out vec4 out_color;

void main() {
    // Calculam iluminarea (umbrele)
    vec3 light_dir = normalize(vec3(0.5, 1.0, 0.3));
    float diffuse = max(dot(normalize(world_normal), light_dir), 0.5);

    vec3 final_color = object_color;

    // Daca obiectul randat este gara centrala, schimbam culoarea gradual spre rosu
    if (is_central_station == 1) {
        vec3 intense_red = vec3(1.0, 0.0, 0.0);
        
        // Interpolam intre culoarea originala (pastel) si rosu intens pe baza timpului ramas
        final_color = mix(object_color, intense_red, time_factor);
    }

    // Aplicam iluminarea peste culoarea rezultata
    out_color = vec4(final_color * diffuse, 1.0);
}