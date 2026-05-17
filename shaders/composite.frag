// compositing shader implemented based on ClearView paper

#version 410 core

out vec4 FragColor;

in vec2 TexCoords;

#define MAX_LAYERS 5

uniform sampler2D uPosTextures[MAX_LAYERS];
uniform sampler2D uNormTextures[MAX_LAYERS];

uniform float uIsoValues[MAX_LAYERS];
uniform vec3 uColors[MAX_LAYERS];
uniform int uShaderTypes[MAX_LAYERS]; // 0 = Diffuse, 1 = Cool to warm, 2 = skin, 3 = bone
uniform int uLayerTypes[MAX_LAYERS];  // 0 = focus, 1 == context

uniform int uNumLayers;

uniform vec2 uMousePos;
uniform vec2 uResolution;
uniform vec3 uSavedHit;
uniform vec3 uCameraPos;

vec3 hotspotPos = vec3(0.221191, 0.197144, 0.498535); // focus point C TODO: remove
float hotspotRadius = 0.3;

vec3 phong(vec3 normal, vec3 lightDir, vec3 viewDir)
{
	vec3 ambient = vec3(0.1);

	// Diffuse
	float diff = max(dot(normal, lightDir), 0.0);
	vec3 diffuse = diff * vec3(1.0);

	// Specular
	vec3 reflectDir = reflect(-lightDir, normal);
	float spec = pow(max(dot(viewDir, reflectDir), 0.0), 7.0);
	vec3 specular = spec * vec3(1.0);

	return ambient + diffuse; // + specular;
}

struct HitData
{
	float depth;
	vec3 pos;
	vec3 norm;
	vec3 color;
	int shaderType;
	int layerType;
};

vec3 applyShader(HitData hitData)
{
	vec3 lightDir = normalize(hitData.pos - uCameraPos);

	if (hitData.shaderType == 0) // Diffuse
	{
		vec3 ambient = vec3(1.0);

		// Diffuse
		float diff = max(dot(hitData.norm, lightDir), 0.0);
		vec3 diffuse = diff * vec3(1.0);

		return (ambient + diffuse) * hitData.color;
	}
	else if (hitData.shaderType == 1) // COOL TO WARM
	{
		vec3 viewDir = normalize(uCameraPos - hitData.pos);
		return phong(hitData.norm, lightDir, viewDir) * hitData.color;
	}
	else if (hitData.shaderType == 2) // SKIN
	{
		vec3 viewDir = normalize(uCameraPos - hitData.pos);
		return phong(hitData.norm, lightDir, viewDir) * hitData.color;
	}
	else if (hitData.shaderType == 3) // BONE
	{
		return hitData.color;
	}

	return hitData.color;
}

float getAlpha(HitData hitData)
{
	vec3 normalLeft = texture(uNormTextures[0], TexCoords + vec2(-1.0 / uResolution.x, 0)).xyz;
	vec3 normalRight = texture(uNormTextures[0], TexCoords + vec2(1.0 / uResolution.x, 0)).xyz;
	vec3 normalUp = texture(uNormTextures[0], TexCoords + vec2(0, -1.0 / uResolution.y)).xyz;
	vec3 normalDown = texture(uNormTextures[0], TexCoords + vec2(0, 1.0 / uResolution.y)).xyz;

	float curvature = length(hitData.norm - normalLeft) + length(hitData.norm - normalRight) +
					  length(hitData.norm - normalUp) + length(hitData.norm - normalDown);

	float curvatureScale = 1.0;
	float scaledCurvature = min(curvature * curvatureScale, 0.7);

	float dist = length(hotspotPos - hitData.pos);
	float radialFactor = dist / hotspotRadius;

	return clamp(max(radialFactor, scaledCurvature), 0.0, 1.0);
}

void main()
{
	HitData hits[MAX_LAYERS];
	int validHits = 0;

	for (int i = 0; i < uNumLayers; i++)
	{
		vec3 pos = texture(uPosTextures[i], TexCoords).xyz;
		if (length(pos) > 0.01)
		{
			hits[validHits].pos = pos;
			hits[validHits].depth = length(pos - uCameraPos);
			hits[validHits].norm = texture(uNormTextures[i], TexCoords).xyz;
			hits[validHits].color = uColors[i];
			hits[validHits].shaderType = uShaderTypes[i];
			hits[validHits].layerType = uLayerTypes[i];
			validHits++;
		}
	}

	for (int i = 0; i < validHits - 1; i++)
	{
		for (int j = 0; j < validHits - i - 1; j++)
		{
			if (hits[j].depth < hits[j + 1].depth)
			{
				HitData temp = hits[j];
				hits[j] = hits[j + 1];
				hits[j + 1] = temp;
			}
		}
	}

	hotspotPos = vec3(0.0);

	if (uMousePos.x >= 0.0 && uMousePos.y >= 0.0)
	{
		vec3 mouseHit = texture(uPosTextures[0], uMousePos / uResolution).xyz;
		if (length(mouseHit) > 0.01)
		{
			hotspotPos = mouseHit;
		}
	}

	vec4 finalColor = vec4(0.0);

	for (int i = 0; i < validHits; i++)
	{
		vec3 color = applyShader(hits[i]);

		float alpha = 1.0;

		if (hits[i].layerType == 1)
		{
			alpha = getAlpha(hits[i]);
		}

		finalColor = mix(finalColor, vec4(color, 1.0), alpha);
	}

	FragColor = finalColor;
}