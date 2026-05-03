#version 410 core

in vec3 vPos;
in vec3 vTexCoord;

out vec4 FragColor;

uniform vec3 uCameraPos;
uniform sampler3D uVolumeData;
uniform sampler1D uTransferFunction; 

uniform int uMode;
uniform float uKt; // Bruckner depth
uniform float uKs; // Bruckner sharpness

struct Ray {
  vec3 origin;
  vec3 direction;
};

struct Hit {
  vec3 near;
  vec3 far;
};

// get gradient analytically by computing partial differentiations numerically
vec3 computeGradient(vec3 texCoord) {
    float h = 1.0 / 128.0; 
    float v0 = texture(uVolumeData, texCoord).r;
    float dx = texture(uVolumeData, texCoord + vec3(h, 0, 0)).r - v0;
    float dy = texture(uVolumeData, texCoord + vec3(0, h, 0)).r - v0;
    float dz = texture(uVolumeData, texCoord + vec3(0, 0, h)).r - v0;
    
    // avoid close to 0
    return vec3(dx, dy, dz) * 50.0; 
}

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
    vec3 boxMin = vec3(-0.5, -0.5, -0.44);
    vec3 boxMax = vec3(0.5, 0.5, 0.44);
    
    Ray ray = Ray(uCameraPos, normalize(vPos - uCameraPos));
    Hit hit = intersectAABB(ray, boxMin, boxMax);

    const int numSteps = 128;
    vec3 texStart = (hit.near - boxMin) / (boxMax - boxMin);
    vec3 texEnd = (hit.far - boxMin) / (boxMax - boxMin);
    vec3 texStep = (texEnd - texStart) / float(numSteps);

    vec3 currTex = texStart;
    vec4 acc = vec4(0.0);
    float accImportance = 0.0; // for importance aware 

for (int i = 0; i < numSteps; i++) {
        float rawDensity = texture(uVolumeData, currTex).r;
        
        // Scale density BEFORE using transfer function
        float density = rawDensity * (65535.0 / 3272.0); 
        
        vec4 color = transferFunction(density);
        
        // Empty space skipping
        if (color.a > 0.01) {
            vec3 grad = computeGradient(currTex);
            float gradMag = length(grad);
            
            float currentAlpha = color.a;

            // METHOD CHOOSING
            if (uMode == 0) {
                // DVR - standard front-to-back, no alpha modification
            }
            else if (uMode == 1) { 
                vec3 L = normalize(uCameraPos - vPos);
                vec3 N = (gradMag > 0.001) ? normalize(grad) : vec3(0.0, 0.0, 1.0);
                
                // 1. Shading intensity
                float shading = max(dot(N, L), 0.0);
                
                // 2. Distance to eye point (normalized 0 to 1)
                // Assuming object is centered at (0,0,0) and bounding box is roughly 1 unit wide
                float distToEye = clamp(length(vPos - uCameraPos) / 3.0, 0.0, 1.0); 
                
                // 3. The exponent term (Kt * shading * (1 - dist) * (1 - acc.a))^Ks
                float exponentBase = uKt * shading * (1.0 - distToEye) * (1.0 - acc.a);
                float exponent = pow(clamp(exponentBase, 0.0, 1.0), uKs);
                
                // 4. Modulate alpha. Clamp gradMag to avoid pow(0, x) dropping alpha to absolute zero abruptly.
                float modulation = pow(clamp(gradMag, 0.001, 1.0), exponent);
                
                currentAlpha *= modulation;
            }
            else if (uMode == 2) { 
                // IMPORTANCE-AWARE
                // TODO
            }
            else if (uMode == 3) { 
                // CLEARVIEW
                // TODO
            }

            // Standard Front-to-back composition
            float weight = (1.0 - acc.a) * currentAlpha;
            acc.rgb += weight * color.rgb;
            acc.a += weight;
        }

        if (acc.a >= 0.95) break; 
        currTex += texStep;
    }

    FragColor = vec4(acc.rgb, 1.0);
}