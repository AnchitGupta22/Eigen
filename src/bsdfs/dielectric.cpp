#include "fresnel.hpp"
#include <lightwave.hpp>

namespace lightwave
{

    class Dielectric : public Bsdf
    {
        ref<Texture> m_ior;
        ref<Texture> m_reflectance;
        ref<Texture> m_transmittance;

    public:
        Dielectric(const Properties &properties)
        {
            m_ior = properties.get<Texture>("ior");
            m_reflectance = properties.get<Texture>("reflectance");
            m_transmittance = properties.get<Texture>("transmittance");
            isSpecular = true;
        }

        BsdfEval evaluate(const Point2 &uv, const Vector &wo,
                          const Vector &wi) const override
        {
            // the probability of a light sample picking exactly the direction `wi'
            // that results from reflecting or refracting `wo' is zero, hence we can
            // just ignore that case and always return black
            return BsdfEval::invalid();
        }

        BsdfSample sample(const Point2 &uv, const Vector &wo,
                          Sampler &rng) const override
        {
            // Compute the index of refraction ratio.
            float ior = m_ior->scalar(uv);

            // Compute the reflection and transmission directions using the Fresnel term.
            const float cos_theta_o = Frame::cosTheta(wo);
            ior = cos_theta_o > 0 ? ior : 1 / ior;

            // Sample reflection or refraction based on Fresnel term.
            const float reflectance = fresnelDielectric(Frame::absCosTheta(wo), ior);
            if (rng.next() < reflectance)
            {
                // Reflect
                const Vector reflected = reflect(wo, Vector(0, 0, 1));
                const Color reflected_weight = m_reflectance->evaluate(uv);
                return BsdfSample{reflected, reflected_weight};
            }
            else
            {
                // Refract
                const Vector refracted = refract(wo, Vector(0, 0, cos_theta_o > 0 ? 1 : -1), ior);
                const Color transmittance_weight = m_transmittance->evaluate(uv);
                return BsdfSample{refracted, transmittance_weight / (ior * ior)};
            }
        }

        std::string toString() const override
        {
            return tfm::format("Dielectric[\n"
                               "  ior           = %s,\n"
                               "  reflectance   = %s,\n"
                               "  transmittance = %s\n"
                               "]",
                               indent(m_ior), indent(m_reflectance),
                               indent(m_transmittance));
        }
    };

} // namespace lightwave

REGISTER_BSDF(Dielectric, "dielectric")
