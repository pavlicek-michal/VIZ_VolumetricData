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

void main() {
  // defines the box containing the ct head data. same values as vertices in
  // main.cpp
  vec3 boxMin = vec3(-0.5, -0.5, -1.0);
  vec3 boxMax = vec3(0.5, 0.5, 1.0);

  // calculate ray from camera to the current pixel
  Ray ray = Ray(uCameraPos, normalize(vPos - uCameraPos));

  // intersect ray with the box
  Hit hit = intersectAABB(ray, boxMin, boxMax);

  // ray marching
  vec3 path = hit.far - hit.near;

  const int numSteps = 100;
  vec3 accumulatedColor = vec3(0.0);

  vec3 texStart = vTexCoord;
  vec3 texEnd = (hit.far - vec3(-0.5, -0.5, -1.0)) / vec3(1.0, 1.0, 2.0);
  vec3 texStep = (texEnd - texStart) / float(numSteps);

  vec3 currTex = texStart;
  for (int currStep = 0; currStep < numSteps; currStep++) {
    float density = texture(uVolumeData, currTex).r * 5;

    vec3 color = vec3(density);
    accumulatedColor += color * density;

    currTex += texStep;
  }

  // FragColor = vec4(vPos, 1.0);
  // FragColor = vec4(hit.near, 1.0);
  FragColor = vec4(accumulatedColor, 1.0);
}