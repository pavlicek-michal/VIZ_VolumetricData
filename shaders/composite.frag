// compositing shader implemented based on ClearView paper

#version 410 core

out vec4 FragColor;

in vec2 TexCoords;

uniform sampler2D posTexture;
uniform sampler2D normalTexture;
uniform sampler2D posTextureFocus;
uniform sampler2D normalTextureFocus;
uniform vec2 uMousePos;
uniform vec2 uResolution;

vec3 hotspotPos = vec3(0.221191, 0.197144, 0.498535); // focus point C
float hotspotRadius = 0.3;

vec3 phong(vec3 normal, vec3 lightDir, vec3 viewDir)
{
	vec3 ambient = vec3(0.3);

	// Diffuse
	float diff = max(dot(normal, lightDir), 0.0);
	vec3 diffuse = diff * vec3(1.0);

	// Specular
	vec3 reflectDir = reflect(-lightDir, normal);
	float spec = pow(max(dot(viewDir, reflectDir), 0.0), 32.0);
	vec3 specular = spec * vec3(1.0);

	return ambient + diffuse + specular;
}

void main()
{
	vec3 position = texture(posTexture, TexCoords).xyz;
	vec3 normal = texture(normalTexture, TexCoords).xyz;

	vec3 positionFocus = texture(posTextureFocus, TexCoords).xyz;
	vec3 normalFocus = texture(normalTextureFocus, TexCoords).xyz;

	if (length(normal) < 0.1)
	{
		FragColor = vec4(0.0, 0.0, 0.0, 1.0);
		return;
	}

	// curvature
	vec3 normalLeft = texture(normalTexture, TexCoords + vec2(-1.0 / uResolution.x, 0)).xyz;
	vec3 normalRight = texture(normalTexture, TexCoords + vec2(1.0 / uResolution.x, 0)).xyz;
	vec3 normalUp = texture(normalTexture, TexCoords + vec2(0, -1.0 / uResolution.y)).xyz;
	vec3 normalDown = texture(normalTexture, TexCoords + vec2(0, 1.0 / uResolution.y)).xyz;

	float curvature = length(normal - normalLeft) + length(normal - normalRight) +
					  length(normal - normalUp) + length(normal - normalDown);
	curvature = curvature / 4.0;

	// curvature focus
	normalLeft = texture(normalTextureFocus, TexCoords + vec2(-1.0 / uResolution.x, 0)).xyz;
	normalRight = texture(normalTextureFocus, TexCoords + vec2(1.0 / uResolution.x, 0)).xyz;
	normalUp = texture(normalTextureFocus, TexCoords + vec2(0, -1.0 / uResolution.y)).xyz;
	normalDown = texture(normalTextureFocus, TexCoords + vec2(0, 1.0 / uResolution.y)).xyz;

	float curvatureFocus = length(normalFocus - normalLeft) + length(normalFocus - normalRight) +
						   length(normalFocus - normalUp) + length(normalFocus - normalDown);
	curvatureFocus = curvatureFocus / 4.0;

	float dist = length(hotspotPos - positionFocus);
	float radialFactor = dist / hotspotRadius;
	float trans = 1.0 - clamp(max(radialFactor, curvatureFocus), 0.0, 1.0);

	vec3 skinColor = vec3(0.8, 0.6, 0.4);
	vec3 boneColor = vec3(1.0, 1.0, 1.0);

	skinColor = phong(normal, normalize(vec3(1.0, 1.0, 1.0)), normalize(-position)) * skinColor;
	boneColor =
		phong(normalFocus, normalize(vec3(1.0, 1.0, -1.0)), normalize(-positionFocus)) * boneColor;

	// mix skin and bone
	vec4 finalColor = mix(vec4(skinColor, 1.0), vec4(boneColor, 1.0), trans);

	// FragColor = vec4(vec3(abs(curvature * 2)), 1.0);
	// FragColor = vec4(abs(position), 1.0);
	FragColor = finalColor;
}