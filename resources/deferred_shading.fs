#version 330 core

in vec2 TexCoords;

out vec4 FragColor;

uniform sampler2D gPosition;
uniform sampler2D gNormal;
uniform sampler2D gAlbedoSpec;

uniform vec3 lightPos;
uniform vec3 lightDiffuse;
uniform vec3 viewPos;

void main()
{
    vec3 FragPos = texture(gPosition, TexCoords).rgb;
    vec3 Normal = texture(gNormal, TexCoords).rgb;
    vec3 Color = texture(gAlbedoSpec, TexCoords).rgb;
    float Specular = texture(gAlbedoSpec, TexCoords).a;

    vec3 ambient = Color * 0.05; // hard-coded ambient component

    vec3 viewDir = normalize(viewPos - FragPos);
    vec3 lightDir = normalize(lightPos - FragPos);

    vec3 diffuse = max(dot(Normal, lightDir), 0.0) * Color * lightDiffuse;

    vec3 halfwayDir = normalize(lightDir + viewDir);
    float spec = pow(max(dot(Normal, halfwayDir), 0.0), 32.0); // hard-coded material shininess
    vec3 specular = lightDiffuse * spec * Specular;

    float distance = length(lightPos - FragPos);
    float attenuation = 1.0 / (distance * distance);

    diffuse *= attenuation;
    specular *= attenuation;

    FragColor = vec4(ambient + diffuse + specular, 1.0);

    // FragColor = vec4(texture(gAlbedoSpec, TexCoords).rgb, 1.0);
    // FragColor = vec4(vec3(texture(gAlbedoSpec, TexCoords).a), 1.0);
    // FragColor = vec4(texture(gNormal, TexCoords).rgb, 1.0);
    // FragColor = vec4(texture(gPosition, TexCoords).rgb, 1.0);
}