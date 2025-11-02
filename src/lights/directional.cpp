#include <lightwave.hpp>

namespace lightwave
{

    class DirectionalLight final : public Light
    {
    public:
        Vector m_direction;
        Vector m_intensity;

        DirectionalLight(const Properties &properties)
        {

            m_direction = properties.get<Vector>("direction");
            m_intensity = properties.get<Vector>("intensity");
        }

        DirectLightSample sampleDirect(const Point &origin,
                                       Sampler &rng) const override
        {

            const Vector wi = m_direction.normalized();
            const float distance = Infinity;
            return DirectLightSample{wi, Color(m_intensity), distance};
        }

        bool canBeIntersected() const override { return false; }

        std::string toString() const override
        {
            return tfm::format("DirectionalLight[\n"
                               "]");
        }
    };

} // namespace lightwave

REGISTER_LIGHT(DirectionalLight, "directional")
