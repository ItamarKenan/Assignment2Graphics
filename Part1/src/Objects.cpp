#include <Objects.h>

#include <cmath>

using glm::vec3;

float scaleParameter = 0.5f;

vec3 checkerboardColor(vec3 rgbColor, vec3 hitPoint)
{
    float checkerboard = 0;
    if (hitPoint.x < 0)
        checkerboard += floor((scaleParameter - hitPoint.x) / scaleParameter);
    else
        checkerboard += floor(hitPoint.x / scaleParameter);

    if (hitPoint.y < 0)
        checkerboard += floor((scaleParameter - hitPoint.y) / scaleParameter);
    else
        checkerboard += floor(hitPoint.y / scaleParameter);

    checkerboard = (checkerboard * 0.5f) - int(checkerboard * 0.5f);
    checkerboard *= 2;
    if (checkerboard > 0.5f)
        return 0.5f * rgbColor;
    return rgbColor;
}

static vec3 Snell(vec3 dir, vec3 normal, float n1, float n2)
{
    float ratio = n1 / n2;
    float cos1 = -glm::dot(normal, dir);
    float sin2 = ratio * sqrt(glm::max(0.0f, 1 - cos1 * cos1));
    float cos2 = sqrt(glm::max(0.0f, 1 - sin2 * sin2));
    return glm::normalize(ratio * dir + (ratio * cos1 - cos2) * normal);
}

bool Sphere::FindPoints(const Ray& ray, float& t1, float& t2) const
{
    vec3 L = center - ray.origin;
    float tm = glm::dot(L, ray.dir);
    float d = glm::length(L - tm * ray.dir);
    if (d > radius)
        return false;

    float th = sqrt(radius * radius - d * d);
    t1 = tm - th;
    t2 = tm + th;
    return true;
}

float Sphere::Intersect(const Ray& ray) const
{
    float t1, t2;
    if (!FindPoints(ray, t1, t2))
        return -1;
    if (t1 > EPS)
        return t1;
    if (t2 > EPS)
        return t2;
    return -1;
}

vec3 Sphere::GetNormal(vec3 point) const
{
    return glm::normalize(point - center);
}

Ray Sphere::Refract(const Ray& ray, vec3 point) const
{
    Ray inside = { point, Snell(ray.dir, GetNormal(point), 1.0f, 1.5f) };

    float t1, t2;
    FindPoints(inside, t1, t2);

    vec3 exitPoint = point + t2 * inside.dir;
    return { exitPoint, Snell(inside.dir, -GetNormal(exitPoint), 1.5f, 1.0f) };
}

Plane::Plane(char type, vec3 abc, float d) : Object(type)
{
    Q0 = -d / glm::dot(abc, abc) * abc;
    normal = glm::normalize(abc);
}

float Plane::Intersect(const Ray& ray) const
{
    float NV = glm::dot(normal, ray.dir);
    if (NV == 0)
        return -1;

    float t = glm::dot(normal, Q0 - ray.origin) / NV;
    if (t > EPS)
        return t;
    return -1;
}

vec3 Plane::GetNormal(vec3 point) const
{
    return normal;
}

vec3 Plane::GetDiffuse(vec3 point) const
{
    return checkerboardColor(color, point);
}
