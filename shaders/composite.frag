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
uniform vec3 uCameraPos;

uniform float uHotspotRadius = 0.3;
uniform float uCurvatureScale = 1.0;
uniform vec3 uLightDir;

uniform int uImportanceMode = 2;
uniform bool uFocusBorderEnabled = false;
uniform vec3 uFocusBorderColor = vec3(0.2, 0.2, 0.2);

struct HitData
{
	float depth;
	vec3 pos;
	vec3 norm;
	vec3 color;
	int shaderType;
	int layerType;
	float alpha;
};

vec3 boneLUT(float index)
{
	return mix(vec3(0.99f), vec3(0.12f), index);
}

vec3 skinLUT(float index)
{
	return mix(vec3(0.53f, 0.47f, 0.45f), vec3(0.95f, 0.88f, 0.82f), index);
}

vec3 coolToWarmLUT(float index)
{
	return mix(vec3(0.36, 0.35, 0.65), vec3(0.59, 0.52, 0.36), index);
}

vec3 applyShader(HitData hitData)
{
	vec3 lightDir = normalize(uLightDir);

	vec3 N = hitData.norm;
	vec3 V = normalize(uCameraPos - hitData.pos);
	vec3 L = V;

	if (hitData.shaderType == 0) // Diffuse
	{
		vec3 ambient = vec3(0.7);

		// Diffuse
		float diff = max(dot(hitData.norm, lightDir), 0.0);
		vec3 diffuse = diff * vec3(1.0);

		return (ambient + diffuse) * hitData.color;
	}
	else if (hitData.shaderType == 1) // COOL TO WARM
	{
		return coolToWarmLUT(clamp(0.5 * dot(L, N) + 0.5, 0.0, 1.0));
	}
	else if (hitData.shaderType == 2) // SKIN
	{
		float NdotV = clamp(dot(N, V), 0.0, 1.0);

		float A_skin = 0.5 * dot(L, N) + 0.45;
		float B_skin = 0.6 - 0.4 * dot(L, V);

		vec3 R = reflect(-V, N);
		float B_star_skin = pow(clamp(dot(R, L), 0.0, 1.0), 4.0);

		float C_skin = 0.5 * B_skin * B_star_skin + 0.5;
		float D_skin = 0.9 * pow(clamp(1.0 - NdotV, 0.0, 1.0), 3.0);

		vec3 colorDiff = skinLUT(clamp(A_skin, 0.0, 1.0));
		vec3 colorSide = (1.0 - NdotV) * skinLUT(clamp(C_skin, 0.0, 1.0));
		vec3 colorHi = skinLUT(clamp(D_skin, 0.0, 1.0));

		if (A_skin <= 0.5)
		{
			float shiftFactor = (0.5 - A_skin) * 2.0;
			colorDiff = mix(colorDiff, vec3(1.0, 0.2, 0.1) * colorDiff, shiftFactor);
		}

		vec3 finalSkin = 0.8 * colorDiff + 0.25 * colorSide + 0.15 * colorHi + 0.1 * B_star_skin;

		return clamp(finalSkin, 0.0, 1.0);
	}
	else if (hitData.shaderType == 3) // BONE
	{
		float A_bone = 0.5 * dot(L, N) + 0.5;
		float B_bone = 0.7 - 0.3 * dot(L, V);
		float C_bone = B_bone * (0.5 - 0.5 * dot(V, N));

		float lookupIndex = clamp(0.6 * A_bone + 0.5 * C_bone, 0.0, 1.0);
		vec3 lutColor = boneLUT(lookupIndex);

		return lutColor;
	}

	return hitData.color;
}

float calculateCurvature(vec3 norm, int layerIndex)
{
	vec3 normalLeft =
		texture(uNormTextures[layerIndex], TexCoords + vec2(-1.0 / uResolution.x, 0)).xyz;
	vec3 normalRight =
		texture(uNormTextures[layerIndex], TexCoords + vec2(1.0 / uResolution.x, 0)).xyz;
	vec3 normalUp =
		texture(uNormTextures[layerIndex], TexCoords + vec2(0, -1.0 / uResolution.y)).xyz;
	vec3 normalDown =
		texture(uNormTextures[layerIndex], TexCoords + vec2(0, 1.0 / uResolution.y)).xyz;

	float curvature = length(norm - normalLeft) + length(norm - normalRight) +
					  length(norm - normalUp) + length(norm - normalDown);
	return curvature;
}

void main()
{
	HitData hits[MAX_LAYERS];
	int validHits = 0;

	vec3 C = vec3(0.0);
	vec3 focusLayerPosAtPixel = vec3(0.0);
	bool focusFound = false;

	for (int i = 0; i < uNumLayers; i++)
	{
		C = texture(uPosTextures[i], uMousePos / uResolution).xyz;
		focusLayerPosAtPixel = texture(uPosTextures[i], TexCoords).xyz;
		focusFound = true;
		break;
	}

	for (int i = 0; i < uNumLayers; i++)
	{
		vec3 pos = texture(uPosTextures[i], TexCoords).xyz;
		vec3 P = pos;
		if (length(pos) > 0.01)
		{
			hits[validHits].pos = pos;
			hits[validHits].depth = length(pos - uCameraPos);
			vec3 norm = texture(uNormTextures[i], TexCoords).xyz;
			hits[validHits].norm = norm;
			hits[validHits].color = uColors[i];
			hits[validHits].shaderType = uShaderTypes[i];
			hits[validHits].layerType = uLayerTypes[i];

			float alpha = 1.0;
			if (uLayerTypes[i] == 1)
			{ // CONTEXT_LAYER
				float s = uHotspotRadius;
				float radialFactor = length(C - P) / s; // |C - P| / s
				float importance = 0.0;

				// Curvature-based
				if (uImportanceMode == 0)
				{
					float curv = calculateCurvature(hits[validHits].norm, i) * uCurvatureScale;
					importance = max(radialFactor, curv);
				}
				// Normal-Distance-based
				else if (uImportanceMode == 1)
				{
					float normalDist = abs(dot(focusLayerPosAtPixel - P, hits[validHits].norm));
					importance = max(radialFactor, normalDist / s);
				}
				// View-Distance-based
				else if (uImportanceMode == 2)
				{
					float viewDist = length(focusLayerPosAtPixel - P);
					importance = max(radialFactor, viewDist / s);
				}

				alpha = clamp(importance, 0.0, 1.0);
			}
			hits[validHits].alpha = alpha;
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

	if (validHits > 0)
	{
		hits[0].alpha = 1.0;
	}

	vec4 finalColor = vec4(0.0);

	// if the outermost layer is on the radius of the hotspot [0.95 - 1], do focus border
	if (uFocusBorderEnabled)
	{
		for (int i = 0; i < validHits; i++)
		{
			if (hits[i].shaderType == 2 && // skin
				length(C - hits[0].pos) >= 0.95 * uHotspotRadius &&
				length(C - hits[0].pos) <= uHotspotRadius)
			{
				finalColor = vec4(uFocusBorderColor, 0.7);
				FragColor = finalColor;
				return;
			}
		}
	}

	for (int i = 0; i < validHits; i++)
	{
		vec3 color = applyShader(hits[i]);

		finalColor = mix(finalColor, vec4(color, 1.0), hits[i].alpha);
	}

	FragColor = finalColor;
}