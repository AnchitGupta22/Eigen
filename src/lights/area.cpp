#include <lightwave.hpp>

namespace lightwave
{

    class AreaLight final : public Light
    {
    public:
        ref<Instance> m_instance;

        AreaLight(const Properties &properties)
        {
            m_instance = properties.getChild<Instance>();
        }

        DirectLightSample sampleDirect(const Point &origin,
                                       Sampler &rng) const override
        {
            // the sample in world coordinate
            const AreaSample sample = m_instance->sampleArea(rng);
            const float distance = (sample.position - origin).length();
            const Vector wi = (sample.position - origin).normalized();
            const float cos_theta = Frame::absCosTheta(sample.frame.toLocal(wi));
            const Color emission = m_instance->emission()->evaluate(sample.uv, sample.frame.toLocal(Vector{sample.position})).value;
            const Color intensity = emission * cos_theta / (sample.pdf * distance * distance);

            return DirectLightSample{wi, intensity, distance};
        }

        // use NNE to sample if the object can't be seen, otherwise use BRDF to sample the light
        bool canBeIntersected() const override
        {
            // return false;
            return m_instance->isVisible();
        }

        std::string toString() const override
        {
            return tfm::format("AreaLight[\n"
                               "  m_instance = %s\n"
                               "]",
                               indent(m_instance));
        }
    };

} // namespace lightwave

REGISTER_LIGHT(AreaLight, "area")
