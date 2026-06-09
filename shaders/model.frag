#version 410 core

in vec3 vNormal;
in vec3 vFragPos;

out vec4 FragColor;

uniform vec3 objectColor;

// Directional light (sun)
uniform vec3 lightDir;
uniform vec3 lightColor;

// Spotlight (attached to camera/player)
uniform vec3 spotPos;
uniform vec3 spotDir;
uniform vec3 spotColor;
uniform float spotCutoff;
uniform float spotOuterCutoff;
uniform float alpha;

void main() {
    vec3 norm = normalize(vNormal);

    // Ambient
    vec3 ambient = 0.15 * lightColor;

    // Directional (sun)
    float diff = max(dot(norm, normalize(-lightDir)), 0.0);
    vec3 diffuse = diff * lightColor;

    // Spotlight
    vec3 toFragment = normalize(vFragPos - spotPos);
    float theta = dot(toFragment, normalize(spotDir));
    float epsilon = spotCutoff - spotOuterCutoff;
    float intensity = clamp((theta - spotOuterCutoff) / epsilon, 0.0, 1.0);
    float spotDist = length(vFragPos - spotPos);
    float attenuation = 1.0 / (1.0 + 0.05 * spotDist + 0.01 * spotDist * spotDist);
    vec3 spot = intensity * attenuation * spotColor;

    vec3 result = (ambient + diffuse + spot) * objectColor;
    FragColor = vec4(result, alpha);
}