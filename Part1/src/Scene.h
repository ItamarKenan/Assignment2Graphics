#pragma once

#include <string>
#include <vector>

#include <glm/glm.hpp>

#include <Objects.h>
#include <Lights.h>

struct Hit
{
    Object* object;
    float t;
    glm::vec3 point;
    glm::vec3 normal;
};

class Scene
{
    private:
        glm::vec3 m_Eye;
        glm::vec3 m_Up;
        glm::vec3 m_Forward;
        float m_Distance;
        float m_ScreenWidth;
        float m_ScreenHeight;

        glm::vec3 m_Ambient;
        std::vector<Object*> m_Objects;
        std::vector<Light*> m_Lights;

        Hit FindIntersection(const Ray& ray) const;
        bool InShadow(glm::vec3 point, const Light* light) const;
        glm::vec3 Phong(const Hit& hit, glm::vec3 V) const;
        glm::vec3 Trace(const Ray& ray, int depth) const;
    public:
        Scene(const std::string& path);
        ~Scene();

        std::vector<unsigned char> Render(int width, int height) const;
};
