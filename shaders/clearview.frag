#version 410 core

in vec3 vPos;
in vec3 vTexCoord;

layout(location = 0) out vec4 outPosition;
layout(location = 1) out vec4 outNormal;

uniform vec3 uCameraPos;
uniform sampler3D uVolumeData;

// ClearView
const float magnifierSize = 140.0;
const float THRESHOLD = 0.5;

uniform float uIsoValue;
uniform int uNumSteps;

vec3 fixedLight = normalize(vec3(1.0, 1.0, 1.0));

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

void main()
{
	outPosition = vec4(0.0);
	outNormal = vec4(0.0);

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

	for (int i = 0; i < 512; i++)
	{
		if (i >= uNumSteps)
			break;

		float rawDensity = texture(uVolumeData, currTex).r;

		// Data are in range 0...3272 (as it is said in the slides), but OpenGL
		// loads them to 16bit (65536 values) variable
		float density = rawDensity * (65535.0 / 3272.0);

		vec3 grad = computeGradient(currTex);
		vec3 normal = normalize(grad);

		if (density > uIsoValue)
		{
			vec3 objectPos = currTex * (boxMax - boxMin) + boxMin;

			outPosition = vec4(objectPos, 1.0);
			outNormal = vec4(normal, 1.0);
			break;
		}

		currTex += texStep;
	}
}