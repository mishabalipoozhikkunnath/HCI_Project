#version 410 core

in float vHeight;
in vec2 vUV;
in vec3 vFragPos;

out vec4 FragColor;

uniform sampler2D grassTex;
uniform sampler2D rockTex;
uniform sampler2D snowTex;

// Spotlight
uniform vec3 spotPos;
uniform vec3 spotDir;
uniform vec3 spotColor;
uniform float spotCutoff;
uniform float spotOuterCutoff;

void main() {
    vec4 grass = texture(grassTex, vUV);
    vec4 rock  = texture(rockTex,  vUV);
    vec4 snow  = texture(snowTex,  vUV);

    vec4 color;
    if (vHeight < 0.5)
        color = mix(grass, rock, vHeight / 0.5);
    else if (vHeight < 0.75)
        color = mix(rock, snow, (vHeight - 0.5) / 0.25);
    else
        color = snow;

    // Spotlight
    vec3 toFragment = normalize(vFragPos - spotPos);
    float theta = dot(toFragment, normalize(spotDir));
    float epsilon = spotCutoff - spotOuterCutoff;
    float intensity = clamp((theta - spotOuterCutoff) / epsilon, 0.0, 1.0);
    float spotDist = length(vFragPos - spotPos);
    float attenuation = 1.0 / (1.0 + 0.05 * spotDist + 0.01 * spotDist * spotDist);
    vec3 spot = intensity * attenuation * spotColor;

    FragColor = vec4(color.rgb * 0.15 + spot * 0.5, 1.0);
}