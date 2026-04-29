#version 410 core

in vec3 vPos;
in vec3 vTexCoord;
out vec4 FragColor;

uniform vec3 uCameraPos;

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
  vec3 boxMin = vec3(-0.5, -0.5, -1.0);
  vec3 boxMax = vec3(0.5, 0.5, 1.0);

  Ray ray = Ray(uCameraPos, normalize(vPos - uCameraPos));

  Hit hit = intersectAABB(ray, boxMin, boxMax);

  // FragColor = vec4(vPos, 1.0);
  FragColor = vec4(hit.far, 1.0);
}