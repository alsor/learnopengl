#version 330 core

in vec2 TexCoords;

out vec4 FragColor;

uniform sampler2D gPosition;
uniform sampler2D gNormal;
uniform sampler2D gAlbedoSpec;

void main()
{
    FragColor = vec4(texture(gAlbedoSpec, TexCoords).rgb, 1.0);
    // FragColor = vec4(vec3(texture(gAlbedoSpec, TexCoords).a), 1.0);
    // FragColor = vec4(texture(gNormal, TexCoords).rgb, 1.0);
    // FragColor = vec4(texture(gPosition, TexCoords).rgb, 1.0);
}