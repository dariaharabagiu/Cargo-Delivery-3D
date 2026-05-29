#version 330

// Input
in vec2 texcoord;

// Uniform properties
uniform sampler2D texture_1;
uniform sampler2D texture_2;
// TODO(student): Declare various other uniforms
uniform int has_texture_2; 

uniform float elapsed_time;
uniform int is_earth;


// Output
layout(location = 0) out vec4 out_color;


void main()
{
    vec2 modified_texcoord = texcoord;
    
    // BONUS 1: Ciclãm textura pe axa OX pentru globul pãmântesc
    if (is_earth == 1)
    {
        // Rota?ie pe axa OX (orizontalã)
        // Viteza = 0.05 (ajusta?i pentru mai rapid/mai lent)
        modified_texcoord.x = texcoord.x + elapsed_time * 0.05;
        
        // OP?IONAL: Folosi?i fract() pentru a men?ine în [0,1]
        // modified_texcoord.x = fract(texcoord.x + elapsed_time * 0.05);
        
        // ALTERNATIVÃ: Rota?ie ?i pe OY
        // modified_texcoord.y = texcoord.y + elapsed_time * 0.02;
    }
    
    vec4 color1 = texture2D(texture_1, modified_texcoord);
    
    if (has_texture_2 == 1)
    {
        vec4 color2 = texture2D(texture_2, modified_texcoord);
        out_color = mix(color1, color2, 0.5);
    }
    else
    {
        out_color = color1;
    }
    
    if (out_color.a < 0.5)
    {
        discard;
    }
}
