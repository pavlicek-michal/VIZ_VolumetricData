in vec3 vPos;
in vec3 vTexCoord;

layout(location = 0) out vec4 FragColor;

uniform vec3 uCameraPos;
uniform sampler3D uVolumeData;
uniform sampler1D uTransferFunction;
uniform vec2 uMousePos;

uniform float uKt; // Bruckner depth
uniform float uKs; // Bruckner sharpness
uniform vec3 uLightDir;
uniform int uNumSteps;
uniform float uPintoImportanceSensitivity;
uniform float uPintoVisibilityScale;

struct Ray
{
	vec3 origin;
	vec3 direction;
};

struct Hit
{
	vec3 near;
	vec3 far;
};

// get gradient analytically by computing partial differentiations numerically
vec3 computeGradient(vec3 texCoord)
{
	float h = 1.0 / 128.0;
	float v0 = texture(uVolumeData, texCoord).r;
	float dx = texture(uVolumeData, texCoord + vec3(h, 0, 0)).r - v0;
	float dy = texture(uVolumeData, texCoord + vec3(0, h, 0)).r - v0;
	float dz = texture(uVolumeData, texCoord + vec3(0, 0, h)).r - v0;

	return vec3(dx, dy, dz) * 50.0;
}

/**
 * Implementing Slab method from GitHub DomNomNom
 * source: https://gist.github.com/DomNomNom/46bb1ce47f68d255fd5d
 */
Hit intersectAABB(Ray ray, vec3 boxMin, vec3 boxMax)
{
	vec3 tMin = (boxMin - ray.origin) / ray.direction;
	vec3 tMax = (boxMax - ray.origin) / ray.direction;

	vec3 t1 = min(tMin, tMax);
	vec3 t2 = max(tMin, tMax);

	float tNear = max(max(t1.x, t1.y), t1.z);
	float tFar = min(min(t2.x, t2.y), t2.z);

	tNear = max(tNear, 0.0);

	Hit hit;
	hit.near = ray.origin + tNear * ray.direction;
	hit.far = ray.origin + tFar * ray.direction;

	return hit;
}

// UNUSED, obsolete
vec4 transferFunction(float d)
{
	if (d < 0.20)
	{
		return vec4(0.0);
	}

	if (d <= 0.28)
	{
		float t = (d - 0.20) / (0.28 - 0.20);
		vec3 color = mix(vec3(0.5, 0.1, 0.1), vec3(0.85, 0.55, 0.4), t);
		return vec4(color, 0.12);
	}

	if (d <= 0.35)
	{
		float t = (d - 0.28) / (0.35 - 0.28);
		vec3 color = mix(vec3(0.85, 0.55, 0.4), vec3(0.9, 0.35, 0.1), t);
		return vec4(color, mix(0.12, 0.8, t));
	}

	if (d <= 0.85)
	{
		float t = (d - 0.35) / (0.85 - 0.35);
		vec3 color = vec3(1.0, 1.0, 1.0);
		return vec4(color, mix(0.8, 1.0, t));
	}

	float t = (d - 0.85) / (1.0 - 0.85);
	vec3 color = vec3(1.0, 0.0, 1.0);
	return vec4(color, 1.0);
}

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
	// defines the box containing the ct head data. same values as vertices in
	// main.cpp
	vec3 boxMin = vec3(-0.5, -0.5, -0.44);
	vec3 boxMax = vec3(0.5, 0.5, 0.44);

	// calculate ray from camera to the current pixel
	Ray ray = Ray(uCameraPos, normalize(vPos - uCameraPos));
	// intersect ray with the box
	Hit hit = intersectAABB(ray, boxMin, boxMax);

	// ray marching
	vec3 texStart = (hit.near - boxMin) / (boxMax - boxMin);

	vec3 texEnd = (hit.far - boxMin) / (boxMax - boxMin);
	vec3 texStep = (texEnd - texStart) / float(uNumSteps);

	vec3 currTex = texStart;
	vec4 accumulatedColor = vec4(0.0);
	float accumulatedColorImportance = 0.0; // for importance aware

	for (int i = 0; i < uNumSteps; i++)
	{
		float rawDensity = texture(uVolumeData, currTex).r;
		// Data are in range 0...3272 (as it is said in the slides), but OpenGL
		// loads them to 16bit (65536 values) variable
		float density = (rawDensity * 65535.0) / 3272.0;
		density = clamp(density, 0.0, 1.0);
		// Fetch color and opacity directly from the 1D texture
		vec4 color = texture(uTransferFunction, density);

		vec3 currentMarchingPos = mix(boxMin, boxMax, currTex);

		// Empty space skipping
		if (color.a > 0.01)
		{
			vec3 grad = computeGradient(currTex);

			float gradMag = length(grad);

			vec3 normal = normalize(grad);
			vec3 viewDir = normalize(uCameraPos - currentMarchingPos);
			vec3 lightDir = normalize(viewDir + uLightDir);
			vec3 phongColor = phong(normal, lightDir, viewDir);
			color.rgb *= phongColor;

			float currentAlpha = color.a;

			// METHOD CHOOSING
#if defined(MODE_DVR)
			// DVR - standard front-to-back, no alpha modification
#elif defined(MODE_BRUCKNER)
			vec3 L = viewDir;
			vec3 N = (gradMag > 0.001) ? normalize(grad) : vec3(0.0, 0.0, 1.0);

			// 1. Shading intensity
			float shading = clamp(length(phongColor) / sqrt(3.0), 0.0, 1.0);

			// 2. Distance to eye point (normalized 0 to 1)
			// Assuming object is centered at (0,0,0) and bounding box is roughly 1
			// unit wide
			float totalRayLength = length(hit.far - hit.near);
			float currentPenetration =
				length(currentMarchingPos - hit.near) / max(totalRayLength, 0.0001);
			currentPenetration = clamp(currentPenetration, 0.0, 1.0);

			float lambda_t = 1.0;
			if (density >= 0.87) // protects enamel from disappearing
			{
				lambda_t = 0.0;
			}
			// 3. The exponent term (Kt * shading * (1 - dist) * (1 - accumulatedColor.a))^Ks
			float exponentBase = (uKt * lambda_t) * shading * (1.0 - currentPenetration) *
								 (1.0 - accumulatedColor.a);

			float exponent = pow(max(exponentBase, 0.0), uKs);

			float normalizedGradMag = clamp(gradMag / 50.0, 0.0, 1.0);
			// 4. Modulate alpha. Clamp gradMag to avoid pow(0, x) dropping alpha to
			// absolute zero abruptly.
			float modulation = pow(clamp(normalizedGradMag, 0.001, 1.0), exponent);

			currentAlpha *= modulation;
#elif defined(MODE_PINTO)
			// IMPORTANCE-AWARE

			// find importance of current sample
			// use gradient size (multiplied by constant 5)
			float sampleImportance = gradMag * uPintoImportanceSensitivity;

			float m = 1.0; // modulation factor

			// if we have more important sample than what we saw so far
			if (sampleImportance > accumulatedColorImportance)
			{
				// how much required visibility the sample wants
				float requiredVisibility =
					1.0 -
					exp((accumulatedColorImportance - sampleImportance) * uPintoVisibilityScale);
				float currentVisibility = 1.0 - accumulatedColor.a;

				// if layers before block view, lower their opacity
				if (currentVisibility < requiredVisibility)
				{
					m = (1.0 - requiredVisibility) / max(accumulatedColor.a, 0.0001);
				}
			}

			// make current layer more visible
			accumulatedColor.rgb *= m;
			accumulatedColor.a *= m;

			// update importance of sample according to the article
			if (sampleImportance > accumulatedColorImportance)
			{
				float newImpArg =
					currentAlpha +
					(1.0 - currentAlpha) * exp(accumulatedColorImportance - sampleImportance);
				accumulatedColorImportance =
					max(accumulatedColorImportance, log(max(newImpArg, 0.0001)) + sampleImportance);
			}
#endif

			// Standard Front-to-back composition
			float weight = (1.0 - accumulatedColor.a) * currentAlpha;
			accumulatedColor.rgb += weight * color.rgb;
			accumulatedColor.a += weight;
		}

		if (accumulatedColor.a >= 0.95)
			break;
		currTex += texStep;
	}
	FragColor = vec4(accumulatedColor.rgb, 1.0);
}