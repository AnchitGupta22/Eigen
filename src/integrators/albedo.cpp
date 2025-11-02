#include <lightwave.hpp>

namespace lightwave
{

    class AlbedoIntegrator : public SamplingIntegrator
    {

    public:
        AlbedoIntegrator(const Properties &properties)
            : SamplingIntegrator(properties)
        {
        }

        Color Li(const Ray &ray, Sampler &rng) override
        {
            // Intersect the ray against the scene and get the intersection information.
            Intersection its = m_scene->intersect(ray, rng);
            if (its)
            {
                // If an intersection occurs, store the albedo at that intersection.
                return its.albedo();
            }

            return Color(0);
        }

        std::string toString() const override
        {
            return tfm::format(
                "AlbedoIntegrator[\n"
                "  sampler = %s,\n"
                "  image = %s,\n"
                "]",
                indent(m_sampler),
                indent(m_image));
        }
    };

} // namespace lightwave

REGISTER_INTEGRATOR(AlbedoIntegrator, "albedo")