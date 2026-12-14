#version 330 core

in vec2 TexCoords;

out vec4 FragColor;

struct DirLight {
    vec3 direction;

    vec3 ambient;
    vec3 diffuse;
    vec3 specular;
};
uniform DirLight dirLight;

uniform sampler2D gPosition;
uniform sampler2D gNormal;
uniform sampler2D gAlbedoSpec;

uniform vec3 viewPos;

vec3 CalcDirLight(DirLight light, vec3 normal, vec3 viewDir);

void main()
{
    // FragColor = vec4(texture(gAlbedoSpec, TexCoords).rgb, 1.0);
    // FragColor = vec4(vec3(texture(gAlbedoSpec, TexCoords).a), 1.0);
    // FragColor = vec4(texture(gNormal, TexCoords).rgb, 1.0);
    // FragColor = vec4(texture(gPosition, TexCoords).rgb, 1.0);

    vec3 norm = texture(gNormal, TexCoords).rgb;
    vec3 FragPos = texture(gPosition, TexCoords).rgb;
    vec3 viewDir = normalize(viewPos - FragPos);

    // directional lighting
    vec3 result = CalcDirLight(dirLight, norm, viewDir);

    FragColor = vec4(result, 1.0);
}

vec3 CalcDirLight(DirLight light, vec3 normal, vec3 viewDir)
{
    vec3 lightDir = normalize(-light.direction);

    // diffuse
    float diff = max(dot(normal, lightDir), 0.0);
    // specular
    vec3 halfwayDir = normalize(lightDir + viewDir);
    float spec = pow(max(dot(normal, halfwayDir), 0.0), 64);

    vec3 ambient = light.ambient * texture(gAlbedoSpec, TexCoords).rgb;
    vec3 diffuse = light.diffuse * diff * texture(gAlbedoSpec, TexCoords).rgb;
    vec3 specular = light.specular * spec * vec3(0.5);

    return (ambient + diffuse + specular);
}
