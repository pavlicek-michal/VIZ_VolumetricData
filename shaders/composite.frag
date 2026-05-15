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
uniform vec3 uSavedHit;

vec3 hotspotPos = vec3(0.221191, 0.197144, 0.498535); // focus point C
float hotspotRadius = 0.35;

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

	// set hotspotPos to mouse
	// first find what mouse hit using posTextureFocus
	vec3 mouseHit;
	if (uMousePos.x < 0.0 || uMousePos.y < 0.0)
	{
		hotspotPos = uSavedHit;
	}
	else
	{
		mouseHit = texture(posTextureFocus, uMousePos / uResolution).xyz;
		// only use mouseHit if it's valid (has been rendered to)
		if (length(mouseHit) > 0.01)
		{
			hotspotPos = mouseHit;
		}
	}

	// curvature focus
	vec3 normalLeft = texture(normalTexture, TexCoords + vec2(-1.0 / uResolution.x, 0)).xyz;
	vec3 normalRight = texture(normalTexture, TexCoords + vec2(1.0 / uResolution.x, 0)).xyz;
	vec3 normalUp = texture(normalTexture, TexCoords + vec2(0, -1.0 / uResolution.y)).xyz;
	vec3 normalDown = texture(normalTexture, TexCoords + vec2(0, 1.0 / uResolution.y)).xyz;

	float curvature = length(normal - normalLeft) + length(normal - normalRight) +
					  length(normal - normalUp) + length(normal - normalDown);

	float curvatureScale = 5.0;
	float scaledCurvature = curvature * curvatureScale;

	float dist = length(hotspotPos - position);
	float radialFactor = dist / hotspotRadius;
	float trans = 1.0 - clamp(max(radialFactor, scaledCurvature), 0.0, 1.0);

	// distance based importance
	// float trans = 1.0 - clamp(max(radialFactor, curvature), 0.0, 1.0);

	vec3 skinColor = vec3(0.8, 0.6, 0.4);
	vec3 boneColor = vec3(1.0, 1.0, 1.0);

	// 1. Light the Skin (using your standard Phong or the paper's custom skin shader)
	skinColor = phong(normal, normalize(vec3(1.0, 1.0, 1.0)), normalize(-position)) * skinColor;

	// 2. Light the Bone (using ClearView's empirical bone shader)
	if (length(positionFocus) > 0.01)
	{
		vec3 L = normalize(vec3(1.0, 1.0, 1.0)); // Light dir
		vec3 N = normalize(normalFocus);		 // Bone normal
		vec3 V = normalize(-positionFocus);		 // View dir

		// Calculate ClearView weights
		float A_bone = 0.5 * dot(L, N) + 0.5;
		float B_bone = 0.7 - 0.3 * dot(L, V);
		float C_bone = B_bone * (0.5 - 0.5 * dot(V, N));

		// Combine for final intensity (clamped between 0 and 1)
		float boneIntensity = clamp(0.6 * A_bone + 0.5 * C_bone, 0.0, 1.0);

		// Apply to base color (or use this as UV.x to sample a 1D gradient texture)
		boneColor = boneColor * boneIntensity;
	}
	else
	{
		boneColor = vec3(0.0, 0.0, 0.0);
	}

	// 3. Mix skin and bone
	vec4 finalColor = mix(vec4(skinColor, 1.0), vec4(boneColor, 1.0), trans);

	// green ring only at the radius boundary
	if (radialFactor > 0.93 && radialFactor < 0.98)
	{
		FragColor = vec4(0.0, 1.0, 0.0, 1.0);
		return;
	}

	if (length(normal) < 0.1)
	{
		FragColor = vec4(0.0, 0.0, 0.0, 1.0); // bg
		return;
	}

	// FragColor = vec4(vec3(abs(curvature * 2)), 1.0);
	// FragColor = vec4(abs(position), 1.0);
	FragColor = finalColor;
}