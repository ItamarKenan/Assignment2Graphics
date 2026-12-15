#include <Scene.h>

#include <cmath>
#include <fstream>

using glm::vec3;

const int MAX_DEPTH = 5;
const vec3 KS(0.7f);

Scene::Scene(const std::string& path)
{
    std::ifstream file(path);
    std::vector<Spotlight*> spots;
    int colors = 0, positions = 0, intensities = 0;

    char c;
    float x, y, z, w;
    while (file >> c >> x >> y >> z >> w)
    {
        vec3 v(x, y, z);

        if (c == 'e')
        {
            m_Eye = v;
            m_Distance = w;
        }
        else if (c == 'u')
        {
            m_Up = v;
            m_ScreenHeight = w;
        }
        else if (c == 'f')
        {
            m_Forward = v;
            m_ScreenWidth = w;
        }
        else if (c == 'a')
        {
            m_Ambient = v;
        }
        else if (c == 'o' || c == 'r' || c == 't')
        {
            if (w > 0)
                m_Objects.push_back(new Sphere(c, v, w));
            else
                m_Objects.push_back(new Plane(c, v, w));
        }
        else if (c == 'c')
        {
            m_Objects[colors]->color = v;
            m_Objects[colors]->shininess = w;
            colors++;
        }
        else if (c == 'd')
        {
            if (w == 1.0f)
            {
                Spotlight* spot = new Spotlight(v);
                spots.push_back(spot);
                m_Lights.push_back(spot);
            }
            else
            {
                m_Lights.push_back(new DirectionalLight(v));
            }
        }
        else if (c == 'p')
        {
            spots[positions]->position = v;
            spots[positions]->cutoff = w;
            positions++;
        }
        else if (c == 'i')
        {
            m_Lights[intensities]->intensity = v;
            intensities++;
        }
    }
}

Scene::~Scene()
{
    for (Object* obj : m_Objects)
        delete obj;
    for (Light* light : m_Lights)
        delete light;
}

Hit Scene::FindIntersection(const Ray& ray) const
{
    Hit hit;
    hit.object = nullptr;
    hit.t = INFINITY;

    for (Object* obj : m_Objects)
    {
        float t = obj->Intersect(ray);
        if (t > 0 && t < hit.t)
        {
            hit.t = t;
            hit.object = obj;
        }
    }

    if (hit.object)
    {
        hit.point = ray.origin + hit.t * ray.dir;
        hit.normal = hit.object->GetNormal(hit.point);
        if (glm::dot(hit.normal, ray.dir) > 0)
            hit.normal = -hit.normal;
    }
    return hit;
}

bool Scene::InShadow(vec3 point, const Light* light) const
{
    if (!light->InCutoff(point))
        return true;

    Hit hit = FindIntersection({ point, light->ToLight(point) });
    return hit.object && hit.t < light->Distance(point);
}

vec3 Scene::Phong(const Hit& hit, vec3 V) const
{
    vec3 KA = hit.object->color;
    vec3 KD = hit.object->GetDiffuse(hit.point);
    vec3 color = KA * m_Ambient;

    for (Light* light : m_Lights)
    {
        if (InShadow(hit.point, light))
            continue;

        vec3 L = light->ToLight(hit.point);
        float NL = glm::dot(hit.normal, L);
        if (NL <= 0)
            continue;

        vec3 R = 2 * NL * hit.normal - L;
        float VR = glm::max(0.0f, glm::dot(V, R));

        color += (KD * NL + KS * pow(VR, hit.object->shininess)) * light->intensity;
    }
    return color;
}

vec3 Scene::Trace(const Ray& ray, int depth) const
{
    if (depth == MAX_DEPTH)
        return vec3(0.0f);

    Hit hit = FindIntersection(ray);
    if (!hit.object)
        return vec3(0.0f);

    if (hit.object->type == 'r')
    {
        vec3 dir = ray.dir - 2 * glm::dot(ray.dir, hit.normal) * hit.normal;
        return Trace({ hit.point, dir }, depth + 1);
    }
    if (hit.object->type == 't')
        return Trace(hit.object->Refract(ray, hit.point), depth + 1);

    return Phong(hit, -ray.dir);
}

std::vector<unsigned char> Scene::Render(int width, int height) const
{
    vec3 forward = glm::normalize(m_Forward);
    vec3 right = glm::normalize(glm::cross(forward, m_Up));
    vec3 up = glm::cross(right, forward);

    vec3 center = m_Eye + m_Distance * forward;
    float pixelW = m_ScreenWidth / width;
    float pixelH = m_ScreenHeight / height;

    std::vector<unsigned char> image(width * height * 3);

    for (int i = 0; i < height; i++)
    {
        for (int j = 0; j < width; j++)
        {
            float x = (j + 0.5f) * pixelW - m_ScreenWidth / 2;
            float y = m_ScreenHeight / 2 - (i + 0.5f) * pixelH;
            vec3 pixel = center + x * right + y * up;

            Ray ray = { m_Eye, glm::normalize(pixel - m_Eye) };
            vec3 color = glm::clamp(Trace(ray, 0), 0.0f, 1.0f);

            int index = (i * width + j) * 3;
            image[index] = (unsigned char)(color.r * 255);
            image[index + 1] = (unsigned char)(color.g * 255);
            image[index + 2] = (unsigned char)(color.b * 255);
        }
    }
    return image;
}
