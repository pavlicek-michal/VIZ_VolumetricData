#version 410 core

in vec3 vPos;
in vec3 vTexCoord;

out vec4 FragColor;

uniform vec3 uCameraPos;
uniform sampler3D uVolumeData;

struct Ray {
  vec3 origin;
  vec3 direction;
};

struct Hit {
  vec3 near;
  vec3 far;
};

/**
 * Implementing Slab method from GitHub DomNomNom
 * source: https://gist.github.com/DomNomNom/46bb1ce47f68d255fd5d
 */
Hit intersectAABB(Ray ray, vec3 boxMin, vec3 boxMax) {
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

vec4 transferFunction(float d) {
  if (d <= 0.1)
    return vec4(0.0);
  if (d <= 0.4)
    return vec4(0.8, 0.6, 0.4, 0.05);
  return vec4(1.0, 1.0, 1.0, 0.5);
}

void main() {
  // defines the box containing the ct head data. same values as vertices in
  // main.cpp
  vec3 boxMin = vec3(-0.5, -0.5, -0.44);
  vec3 boxMax = vec3(0.5, 0.5, 0.44);
  vec3 boxSize = boxMax - boxMin;

  // calculate ray from camera to the current pixel
  Ray ray = Ray(uCameraPos, normalize(vPos - uCameraPos));

  // intersect ray with the box
  Hit hit = intersectAABB(ray, boxMin, boxMax);

  // ray marching
  const int numSteps = 128;

  vec3 texStart = (hit.near - boxMin) / boxSize;
  vec3 texEnd = (hit.far - boxMin) / boxSize;

  vec3 texDir = (texEnd - texStart);
  vec3 texStep = texDir / float(numSteps);

  vec3 currTex = texStart;
  vec4 accumulatedColor = vec4(0.0);
  for (int currStep = 0; currStep < numSteps; currStep++) {
    float rawDensity = texture(uVolumeData, currTex).r;

    // Data are in range 0...3272 (as it is said in the slides), but OpenGL
    // loads them to 16bit (65536 values) variable
    float density = rawDensity * (65535.0 / 3272.0);

    vec4 sampleColor = transferFunction(density);
    float alphaWeight = (1.0 - accumulatedColor.a) * sampleColor.a;

    accumulatedColor.rgb += alphaWeight * sampleColor.rgb;
    accumulatedColor.a += alphaWeight;

    currTex += texStep;
  }

  FragColor = vec4(accumulatedColor.rgb, 1.0);
}