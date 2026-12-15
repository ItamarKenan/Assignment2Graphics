#version 300 es
precision highp float;
precision highp int;

struct Camera {
    vec3 pos;
    vec3 forward;
    vec3 right;
    vec3 up;
};

struct Plane {
    vec3 point;
    vec3 normal;
    vec3 color;
};

struct Sphere {
    vec3 center;
    float radius;
    vec3 color;
    int type; // 0: opaque, 1: reflective, 2: refractive
};

struct Light {
    vec3 position;
    vec3 direction;
    vec3 color;
    float shininess;
    float cutoff; // if > 0.0 then spotlight else directional light
};

struct HitInfo {
    vec3 rayOrigin;
    vec3 rayDir;
    float t;
    vec3 baseColor;
    vec3 diffuseColor;
    int inside; // 1 if inside the sphere, 0 otherwise
    vec3 hitPoint;
    vec3 normal;
    int type; // 0: diffuse, 1: reflective
};

const int TYPE_DIFFUSE = 0;
const int TYPE_REFLECTIVE = 1;
const int TYPE_REFRACTIVE = 2;

const int MAX_SPHERES = 16;
const int MAX_LIGHTS = 4;
const int MAX_DEPTH = 5;

const float EPS = 0.001;
const vec3 AMBIENT = vec3(0.2);
const vec3 KS = vec3(0.7);

in vec2 vUV;
out vec4 FragColor;

uniform float uTime;
uniform ivec2 uResolution; // width and height of canvas


uniform Camera cam;
uniform Sphere uSpheres[MAX_SPHERES];
uniform int uNumSpheres;

uniform Light uLights[MAX_LIGHTS];
uniform int uNumLights;

uniform Plane uPlane;

vec3 checkerboardColor(vec3 rgbColor, vec3 hitPoint) {
    // Checkerboard pattern
    float scaleParameter = 2.0;
    float checkerboard = 0.0;
    if (hitPoint.x < 0.0) {
    checkerboard += floor((0.5 - hitPoint.x) / scaleParameter);
    }
    else {
    checkerboard += floor(hitPoint.x / scaleParameter);
    }
    if (hitPoint.z < 0.0) {
    checkerboard += floor((0.5 - hitPoint.z) / scaleParameter);
    }
    else {
    checkerboard += floor(hitPoint.z / scaleParameter);
    }
    checkerboard = (checkerboard * 0.5) - float(int(checkerboard * 0.5));
    checkerboard *= 2.0;
    if (checkerboard > 0.5) {
    return 0.5 * rgbColor;
    }
    return rgbColor;
}

float intersectSphere(Sphere sphere, vec3 rayOrigin, vec3 rayDir) {
    vec3 L = sphere.center - rayOrigin;
    float tm = dot(L, rayDir);
    float d = length(L - tm * rayDir);
    if (d > sphere.radius) {
        return -1.0;
    }

    float th = sqrt(sphere.radius * sphere.radius - d * d);
    if (tm - th > EPS) {
        return tm - th;
    }
    if (tm + th > EPS) {
        return tm + th;
    }
    return -1.0;
}

float intersectPlane(Plane plane, vec3 rayOrigin, vec3 rayDir) {
    float NV = dot(plane.normal, rayDir);
    if (NV == 0.0) {
        return -1.0;
    }

    float t = dot(plane.normal, plane.point - rayOrigin) / NV;
    if (t > EPS) {
        return t;
    }
    return -1.0;
}

HitInfo intersectScene(vec3 rayOrigin, vec3 rayDir) {
    HitInfo hit;
    hit.rayOrigin = rayOrigin;
    hit.rayDir = rayDir;
    hit.t = -1.0;
    hit.baseColor = vec3(0.0);
    hit.diffuseColor = vec3(0.0);
    hit.inside = 0;
    hit.hitPoint = vec3(0.0);
    hit.normal = vec3(0.0);
    hit.type = TYPE_DIFFUSE;

    float t = intersectPlane(uPlane, rayOrigin, rayDir);
    if (t > 0.0) {
        hit.t = t;
        hit.hitPoint = rayOrigin + t * rayDir;
        hit.normal = uPlane.normal;
        if (dot(hit.normal, rayDir) > 0.0) {
            hit.normal = -hit.normal;
        }
        hit.baseColor = uPlane.color;
        hit.diffuseColor = checkerboardColor(uPlane.color, hit.hitPoint);
    }

    for (int i = 0; i < uNumSpheres; i++) {
        t = intersectSphere(uSpheres[i], rayOrigin, rayDir);
        if (t > 0.0 && (hit.t < 0.0 || t < hit.t)) {
            hit.t = t;
            hit.hitPoint = rayOrigin + t * rayDir;
            hit.normal = normalize(hit.hitPoint - uSpheres[i].center);
            hit.inside = 0;
            if (dot(hit.normal, rayDir) > 0.0) {
                hit.normal = -hit.normal;
                hit.inside = 1;
            }
            hit.baseColor = uSpheres[i].color;
            hit.diffuseColor = uSpheres[i].color;
            hit.type = uSpheres[i].type;
        }
    }
    return hit;
}

vec3 reflectRay(vec3 dir, vec3 normal) {
    return dir - 2.0 * dot(dir, normal) * normal;
}

vec3 refractRay(vec3 dir, vec3 normal, float n1, float n2) {
    float ratio = n1 / n2;
    float cos1 = -dot(normal, dir);
    float sin2 = ratio * sqrt(max(0.0, 1.0 - cos1 * cos1));
    float cos2 = sqrt(max(0.0, 1.0 - sin2 * sin2));
    return normalize(ratio * dir + (ratio * cos1 - cos2) * normal);
}

vec3 phong(HitInfo hit) {
    vec3 V = -hit.rayDir;
    vec3 color = hit.baseColor * AMBIENT;

    for (int i = 0; i < uNumLights; i++) {
        vec3 L = -normalize(uLights[i].direction);
        float lightDist = -1.0;

        if (uLights[i].cutoff > 0.0) {
            vec3 toLight = uLights[i].position - hit.hitPoint;
            lightDist = length(toLight);
            L = toLight / lightDist;
            if (dot(-L, normalize(uLights[i].direction)) < uLights[i].cutoff) {
                continue;
            }
        }

        float NL = dot(hit.normal, L);
        if (NL <= 0.0) {
            continue;
        }

        HitInfo block = intersectScene(hit.hitPoint, L);
        if (block.t > 0.0 && (lightDist < 0.0 || block.t < lightDist)) {
            continue;
        }

        vec3 R = 2.0 * NL * hit.normal - L;
        float VR = max(0.0, dot(V, R));
        color += (hit.diffuseColor * NL + KS * pow(VR, uLights[i].shininess)) * uLights[i].color;
    }
    return color;
}

/* calculates color based on hit data and uv coordinates */
vec3 calcColor(HitInfo hitInfo) {
    HitInfo hit = hitInfo;

    for (int i = 0; i < MAX_DEPTH; i++) {
        if (hit.t < 0.0) {
            return vec3(0.0);
        }
        if (hit.type == TYPE_DIFFUSE) {
            return phong(hit);
        }

        vec3 dir;
        if (hit.type == TYPE_REFLECTIVE) {
            dir = reflectRay(hit.rayDir, hit.normal);
        }
        else {
            if (hit.inside == 0) {
                dir = refractRay(hit.rayDir, hit.normal, 1.0, 1.5);
                hit = intersectScene(hit.hitPoint, dir);
            }
            dir = refractRay(hit.rayDir, hit.normal, 1.5, 1.0);
        }
        hit = intersectScene(hit.hitPoint, dir);
    }
    return vec3(0.0);
}

/* scales UV coordinates based on resolution
 * uv given uv are [0, 1] range
 * returns new coordinates where y range [-1, 1] and x scales according to window resolution
 */
vec2 scaleUV(vec2 uv) {
    vec2 scaled = 2.0 * uv - 1.0;
    scaled.x *= float(uResolution.x) / float(uResolution.y);
    return scaled;
}

void main() {
    vec2 uv = scaleUV(vUV);
    vec3 rayDir = normalize(cam.forward + uv.x * cam.right + uv.y * cam.up);

    HitInfo hitInfo = intersectScene(cam.pos, rayDir);
    vec3 color = calcColor(hitInfo);

    FragColor = vec4(clamp(color, 0.0, 1.0), 1.0);
}
