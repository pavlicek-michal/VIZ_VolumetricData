#version 410 core

out vec4 FragColor;

in vec2 TexCoords;

uniform sampler2D posTexture;
uniform sampler2D normalTexture;
uniform vec2 uMousePos;
uniform vec2 uResolution;

void main()
{
	vec3 position = texture(posTexture, TexCoords).xyz;
	vec3 normal = texture(normalTexture, TexCoords).xyz;

	if (length(normal) < 0.1)
	{
		FragColor = vec4(1.0, 0.2, 0.2, 1.0);
		return;
	}

	FragColor = vec4(abs(normal), 1.0);
}