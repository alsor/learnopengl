#version 330 core

in vec3 FragPos;
in vec2 TexCoords;
in vec3 TangentLightPos;
in vec3 TangentViewPos;
in vec3 TangentFragPos;

out vec4 FragColor;

struct Material {
    sampler2D texture_diffuse1;
    sampler2D texture_normal1;
    sampler2D texture_depth1;
};
uniform Material material;

uniform float height_scale;

struct PointLight {
    vec3 ambient;
    vec3 diffuse;
    vec3 specular;
};
#define NR_POINT_LIGHTS 1
uniform PointLight pointLights[NR_POINT_LIGHTS];

vec3 CalcPointLight(PointLight light, vec3 lightPos, vec3 normal, vec3 fragPos, vec3 viewDir, vec2 texCoords);
vec2 ParallaxMapping(vec2 texCoords, vec3 viewDir);

void main()
{
    vec3 viewDir = normalize(TangentViewPos - TangentFragPos);
    vec2 texCoords = ParallaxMapping(TexCoords, viewDir);
    if (texCoords.x > 1.0  || texCoords.y > 1.0 || texCoords.x < 0.0 || texCoords.y < 0.0)
        discard;

    vec3 norm = texture(material.texture_normal1, texCoords).rgb;
    norm = normalize(norm * 2.0 - 1.0);

    vec3 result = vec3(0.0);
    // point lights
    for (int i = 0; i < NR_POINT_LIGHTS; i++)
    {
        result += CalcPointLight(pointLights[i], TangentLightPos, norm, TangentFragPos, viewDir, texCoords);
    }

    FragColor = vec4(result, 1.0);
}

vec3 CalcPointLight(PointLight light, vec3 lightPos, vec3 normal, vec3 fragPos, vec3 viewDir, vec2 texCoords)
{
    vec3 lightDir = normalize(lightPos - fragPos);

    // diffuse
    float diff = max(dot(normal, lightDir), 0.0);
    // specular
    vec3 halfwayDir = normalize(lightDir + viewDir);
    float spec = pow(max(dot(normal, halfwayDir), 0.0), 64);
    // attenuation
    // float distance = length(light.position - fragPos);
    // float attenuation = 1.0 / (distance * distance);
    // float attenuation = 1.0 / distance;

    vec3 ambient = light.ambient * texture(material.texture_diffuse1, texCoords).rgb;
    vec3 diffuse = light.diffuse * diff * texture(material.texture_diffuse1, texCoords).rgb;
    vec3 specular = light.specular * spec * light.specular;
    // ambient *= attenuation;
    // diffuse *= attenuation;
    // specular *= attenuation;

    return (ambient + diffuse + specular);
}

// simple parallax
// vec2 ParallaxMapping(vec2 texCoords, vec3 viewDir)
// {
//     float height = texture(material.texture_depth1, texCoords).r;
//     vec2 p = viewDir.xy / viewDir.z * (height * height_scale);
//     // vec2 p = viewDir.xy * (height * height_scale);
//     return texCoords - p;
// }

// multiple samples parallax
vec2 ParallaxMapping(vec2 texCoords, vec3 viewDir)
{
    const float minLayers = 8.0;
    const float maxLayers = 32.0;
    float numLayers = mix(maxLayers, minLayers, max(dot(vec3(0.0, 0.0, 1.0), viewDir), 0.0));
    float layerDepth = 1.0 / numLayers;
    float currentLayerDepth = 0.0;
    vec2 P = viewDir.xy / viewDir.z * height_scale;
    vec2 deltaTexCoords = P / numLayers;

    vec2 currentTexCoords = texCoords;
    float currentDepthMapValue = texture(material.texture_depth1, currentTexCoords).r;

    while (currentLayerDepth < currentDepthMapValue)
    {
        currentTexCoords -= deltaTexCoords;
        currentDepthMapValue = texture(material.texture_depth1, currentTexCoords).r;
        currentLayerDepth += layerDepth;
    }

    // occlusion mapping improvement
    vec2 prevTexCoords = currentTexCoords + deltaTexCoords;
    float afterDepth = currentDepthMapValue - currentLayerDepth;
    float beforeDepth = texture(material.texture_depth1, prevTexCoords).r - currentLayerDepth + layerDepth;
    float weight = afterDepth / (afterDepth - beforeDepth);
    vec2 finalTexCoords = prevTexCoords * weight + currentTexCoords * (1.0 - weight);

    return finalTexCoords;
}