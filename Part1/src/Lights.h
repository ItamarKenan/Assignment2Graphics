#pragma once

#include <cmath>

#include <glm/glm.hpp>

class Light
{
    public:
        glm::vec3 direction;
        glm::vec3 intensity;

        Light(glm::vec3 direction) : direction(glm::normalize(direction)), intensity(0.0f) {}
        virtual ~Light() {}

        virtual glm::vec3 ToLight(glm::vec3 point) const = 0;
        virtual float Distance(glm::vec3 point) const = 0;
        virtual bool InCutoff(glm::vec3 point) const = 0;
};

class DirectionalLight : public Light
{
    public:
        DirectionalLight(glm::vec3 direction) : Light(direction) {}

        glm::vec3 ToLight(glm::vec3 point) const override { return -direction; }
        float Distance(glm::vec3 point) const override { return INFINITY; }
        bool InCutoff(glm::vec3 point) const override { return true; }
};

class Spotlight : public Light
{
    public:
        glm::vec3 position;
        float cutoff;

        Spotlight(glm::vec3 direction) : Light(direction), position(0.0f), cutoff(0.0f) {}

        glm::vec3 ToLight(glm::vec3 point) const override { return glm::normalize(position - point); }
        float Distance(glm::vec3 point) const override { return glm::length(position - point); }
        bool InCutoff(glm::vec3 point) const override { return glm::dot(-ToLight(point), direction) >= cutoff; }
};
