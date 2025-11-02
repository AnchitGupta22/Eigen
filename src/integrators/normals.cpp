#include <lightwave.hpp>

namespace lightwave
{

    class NormalIntegrator : public SamplingIntegrator
    {
        /// @brief Whether to remap normals between [-1, 1] to the interval [0, 1].
        bool m_remap;

    public:
        NormalIntegrator(const Properties &properties)
            : SamplingIntegrator(properties)
        {
            m_remap = properties.get<bool>("remap", true);
        }

        Color Li(const Ray &ray, Sampler &rng) override
        {
            // Intersect the ray against the scene and get the intersection information.
            Intersection its = m_scene->intersect(ray, rng);
            if (!its.position.isZero())
            {
                // If an intersection occurs, store the normal at that intersection.
                Vector normal = its.frame.normal;

                // Remap normals between [-1,1] to the interval [0,1] if m_remap is set to true.
                if (m_remap)
                {
                    // Remapping logic: map [-1,1] to [0,1]
                    normal = (normal + Vector(1.0)) * 0.5;
                }

                return Color(normal);
            }

            // Return a distinct color (e.g., black) for no intersection and remap to [0,1]
            float black = (0 + 1) * 0.5;
            return Color(black);
        }

        std::string toString() const override
        {
            return tfm::format(
                "NormalIntegrator[\n"
                "  sampler = %s,\n"
                "  image = %s,\n"
                "]",
                indent(m_sampler),
                indent(m_image));
        }
    };

} // namespace lightwave

REGISTER_INTEGRATOR(NormalIntegrator, "normals")