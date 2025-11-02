#include <lightwave.hpp>

namespace lightwave
{

    class PointLight final : public Light
    {
    public:
        Vector m_postion;
        Vector m_power;

        PointLight(const Properties &properties)
        {

            m_postion = properties.get<Vector>("position");
            m_power = properties.get<Vector>("power");
        }

        DirectLightSample sampleDirect(const Point &origin,
                                       Sampler &rng) const override
        {

            // generally samples a random point on the light source
            const Vector sample_light_point = m_postion;
            // point from query point to light source
            const Vector wi = (sample_light_point - origin).normalized();
            const float distance = (sample_light_point - origin).length();
            // convert from power (or flux) to intensity first and account for the falloff distance of a point light
            const Color color = Color(m_power / (4 * Pi * distance * distance));
            // returns its direction, weight, distance
            return DirectLightSample{wi, color, distance};
        }

        bool canBeIntersected() const override { return false; }

        std::string toString() const override
        {
            return tfm::format("PointLight[\n"
                               "]");
        }
    };

} // namespace lightwave

REGISTER_LIGHT(PointLight, "point")
