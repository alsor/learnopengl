#version 330 core

in vec2 TexCoords;
in vec3 FragPos;
in vec3 TangentLightPos;
in vec3 TangentViewPos;
in vec3 TangentFragPos;

out vec4 FragColor;

struct Material {
    sampler2D texture_diffuse1;
    sampler2D texture_specular1;
    sampler2D texture_normal1;
    float shininess;
};
uniform Material material;

uniform vec3 lightAmbient;
uniform vec3 lightDiffuse;
uniform vec3 lightSpecular;

uniform samplerCube shadowMap;
uniform vec3 lightPos;
uniform vec3 viewPos;
uniform float far_plane;

void main()
{
    vec3 normal = texture(material.texture_normal1, TexCoords).rgb;
    normal = normalize(normal * 2.0 - 1.0);
    vec3 viewDir = normalize(TangentViewPos - TangentFragPos);
    vec3 lightDir = normalize(TangentLightPos - TangentFragPos);

    // diffuse
    float diff = max(dot(normal, lightDir), 0.0);
    // specular
    vec3 halfwayDir = normalize(lightDir + viewDir);
    float spec = pow(max(dot(normal, halfwayDir), 0.0), material.shininess);
    // attenuation
    float distance = length(TangentLightPos - TangentFragPos);
    // float attenuation = 1.0 / (distance * distance);
    float attenuation = 1.0 / distance;

    vec3 ambient = lightAmbient * texture(material.texture_diffuse1, TexCoords).rgb;
    vec3 diffuse = lightDiffuse * diff * texture(material.texture_diffuse1, TexCoords).rgb;
    vec3 specular = lightSpecular * spec * texture(material.texture_specular1, TexCoords).rgb;
    ambient *= attenuation;
    diffuse *= attenuation;
    specular *= attenuation;

    // shadow calculation
    vec3 fragToLight = FragPos - lightPos;
    float currentDepth = length(fragToLight);

    // no PCF
    // float closestDepth = texture(shadowMap, fragToLight).r;
    // closestDepth *= far_plane;
    // float bias = 0.05;
    // float shadow = currentDepth - bias > closestDepth ? 1.0 : 0.0;

    // optimized PCF
    float shadow = 0.0;
    float bias = 0.05;
    vec3 sampleOffsetDirections[20] = vec3[]
    (
        vec3( 1,  1,  1), vec3( 1, -1,  1), vec3(-1, -1,  1), vec3(-1,  1,  1), 
        vec3( 1,  1, -1), vec3( 1, -1, -1), vec3(-1, -1, -1), vec3(-1,  1, -1),
        vec3( 1,  1,  0), vec3( 1, -1,  0), vec3(-1, -1,  0), vec3(-1,  1,  0),
        vec3( 1,  0,  1), vec3(-1,  0,  1), vec3( 1,  0, -1), vec3(-1,  0, -1),
        vec3( 0,  1,  1), vec3( 0, -1,  1), vec3( 0, -1, -1), vec3( 0,  1, -1)
    ); 
    int samples = 20;
    float diskRadius = 0.005;
    // float viewDistance = length(viewPos - FragPos);
    // float diskRadius = (1.0 + (viewDistance / far_plane)) / 25.0;
    for (int i = 0; i < samples; ++i)
    {
        float closestDepth = texture(shadowMap, fragToLight + sampleOffsetDirections[i] * diskRadius).r;
        closestDepth *= far_plane;
        if (currentDepth - bias > closestDepth)
            shadow += 1.0;
    }
    shadow /= float(samples);

    // FragColor = vec4(vec3(currentDepth / 50.0), 1.0);
    // FragColor = vec4(vec3(closestDepth / far_plane), 1.0);
    // FragColor = vec4(vec3(texture(shadowMap, fragToLight).r), 1.0);
    // FragColor = vec4(texture(material.texture_specular1, TexCoords).rgb, 1.0);
    // FragColor = vec4(texture(material.texture_normal1, TexCoords).rgb, 1.0);

    FragColor = vec4((ambient + (1.0 - shadow) * (diffuse + specular)), 1.0);
}

