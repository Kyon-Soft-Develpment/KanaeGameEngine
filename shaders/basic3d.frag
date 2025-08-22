#version 450

layout(binding = 1) uniform MaterialUBO {
    vec4 albedo;
    vec3 metallicRoughnessAO;
    vec4 emissive;
    float alphaCutoff;
    float alphaMode;
} material;

layout(binding = 2) uniform sampler2D albedoTexture;
layout(binding = 3) uniform sampler2D normalTexture;
layout(binding = 4) uniform sampler2D metallicRoughnessTexture;
layout(binding = 5) uniform sampler2D emissiveTexture;

layout(location = 0) in vec3 fragWorldPos;
layout(location = 1) in vec3 fragNormal;
layout(location = 2) in vec2 fragTexCoord;
layout(location = 3) in vec3 fragTangent;
layout(location = 4) in vec3 fragBitangent;

layout(location = 0) out vec4 outColor;

vec3 calculatePBR(vec3 albedo, float metallic, float roughness, vec3 normal, vec3 viewDir, vec3 lightDir, vec3 lightColor) {
    vec3 halfwayDir = normalize(lightDir + viewDir);
    
    float NDF = max(dot(normal, halfwayDir), 0.0);
    NDF = pow(NDF, 2.0 / (roughness * roughness + 0.001));
    
    float NdotL = max(dot(normal, lightDir), 0.0);
    float NdotV = max(dot(normal, viewDir), 0.0);
    
    vec3 F0 = mix(vec3(0.04), albedo, metallic);
    vec3 F = F0 + (1.0 - F0) * pow(1.0 - max(dot(halfwayDir, viewDir), 0.0), 5.0);
    
    vec3 kS = F;
    vec3 kD = vec3(1.0) - kS;
    kD *= 1.0 - metallic;
    
    vec3 diffuse = kD * albedo / 3.14159265;
    vec3 specular = NDF * F / max(4.0 * NdotV * NdotL, 0.001);
    
    return (diffuse + specular) * lightColor * NdotL;
}

void main() {
    vec4 albedoSample = texture(albedoTexture, fragTexCoord) * material.albedo;
    vec3 normalSample = normalize(texture(normalTexture, fragTexCoord).rgb * 2.0 - 1.0);
    vec3 metallicRoughness = texture(metallicRoughnessTexture, fragTexCoord).rgb;
    vec3 emissiveSample = texture(emissiveTexture, fragTexCoord).rgb * material.emissive.rgb;
    
    if (material.alphaMode == 1.0 && albedoSample.a < material.alphaCutoff) {
        discard;
    }
    
    vec3 normal = normalize(fragNormal);
    vec3 tangent = normalize(fragTangent);
    vec3 bitangent = normalize(fragBitangent);
    mat3 TBN = mat3(tangent, bitangent, normal);
    normal = normalize(TBN * normalSample);
    
    vec3 viewDir = normalize(-fragWorldPos);
    vec3 lightDir = normalize(vec3(1.0, 1.0, 1.0));
    vec3 lightColor = vec3(1.0);
    
    float metallic = metallicRoughness.b * material.metallicRoughnessAO.x;
    float roughness = metallicRoughness.g * material.metallicRoughnessAO.y;
    float ao = metallicRoughness.r * material.metallicRoughnessAO.z;
    
    vec3 color = calculatePBR(albedoSample.rgb, metallic, roughness, normal, viewDir, lightDir, lightColor);
    
    vec3 ambient = vec3(0.03) * albedoSample.rgb * ao;
    color += ambient + emissiveSample;
    
    color = color / (color + vec3(1.0));
    color = pow(color, vec3(1.0/2.2));
    
    outColor = vec4(color, albedoSample.a);
}