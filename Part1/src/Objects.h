#pragma once

#include <glm/glm.hpp>

const float EPS = 0.001f;

extern float scaleParameter;

glm::vec3 checkerboardColor(glm::vec3 rgbColor, glm::vec3 hitPoint);

struct Ray
{
    glm::vec3 origin;
    glm::vec3 dir;
};

class Object
{
    public:
        char type;
        glm::vec3 color;
        float shininess;

        Object(char type) : type(type), color(0.0f), shininess(1.0f) {}
        virtual ~Object() {}

        virtual float Intersect(const Ray& ray) const = 0;
        virtual glm::vec3 GetNormal(glm::vec3 point) const = 0;
        virtual glm::vec3 GetDiffuse(glm::vec3 point) const { return color; }
        virtual Ray Refract(const Ray& ray, glm::vec3 point) const { return { point, ray.dir }; }
};

class Sphere : public Object
{
    private:
        bool FindPoints(const Ray& ray, float& t1, float& t2) const;
    public:
        glm::vec3 center;
        float radius;

        Sphere(char type, glm::vec3 center, float radius)
            : Object(type), center(center), radius(radius) {}

        float Intersect(const Ray& ray) const override;
        glm::vec3 GetNormal(glm::vec3 point) const override;
        Ray Refract(const Ray& ray, glm::vec3 point) const override;
};

class Plane : public Object
{
    public:
        glm::vec3 Q0;
        glm::vec3 normal;

        Plane(char type, glm::vec3 abc, float d);

        float Intersect(const Ray& ray) const override;
        glm::vec3 GetNormal(glm::vec3 point) const override;
        glm::vec3 GetDiffuse(glm::vec3 point) const override;
};
