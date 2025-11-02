#include "fresnel.hpp"
#include "microfacet.hpp"
#include <lightwave.hpp>

namespace lightwave
{

    class RoughConductor : public Bsdf
    {
        ref<Texture> m_reflectance;
        ref<Texture> m_roughness;

    public:
        RoughConductor(const Properties &properties)
        {
            m_reflectance = properties.get<Texture>("reflectance");
            m_roughness = properties.get<Texture>("roughness");
        }

        BsdfEval evaluate(const Point2 &uv, const Vector &wo,
                          const Vector &wi) const override
        {
            // Using the squared roughness parameter results in a more gradual
            // transition from specular to rough. For numerical stability, we avoid
            // extremely specular distributions (alpha values below 10^-3)
            const auto alpha = std::max(float(1e-3), sqr(m_roughness->scalar(uv)));

            // Compute the microfacet normal from wi and wo
            const Vector wh = (wi + wo).normalized();

            // Compute the reflectance color
            const Color R = m_reflectance->evaluate(uv);

            // Compute the microfacet distribution
            const float D = microfacet::evaluateGGX(alpha, wh);

            // Smith masking-shadowing function for the incident direction
            const float G1i = microfacet::smithG1(alpha, wh, wi);

            // Smith masking-shadowing function for the outgoing direction
            const float G1o = microfacet::smithG1(alpha, wh, wo);

            // Combine all terms in the BSDF expression
            const float factor = (4.0f * Frame::absCosTheta(wo));
            if (abs(factor) == 0.0f)
            {
                return BsdfEval::invalid();
            }

            const Color result = (R * D * G1i * G1o / factor);

            return BsdfEval{result};
        }

        BsdfSample sample(const Point2 &uv, const Vector &wo,
                          Sampler &rng) const override
        {
            const auto alpha = std::max(float(1e-3), sqr(m_roughness->scalar(uv)));

            // Sample a microfacet normal
            const Vector wh = microfacet::sampleGGXVNDF(alpha, wo, rng.next2D());

            // Compute the reflected direction
            const Vector wi = reflect(wo, wh);

            // Compute the reflectance color
            const Color R = m_reflectance->evaluate(uv);

            // Smith masking-shadowing function for the incident direction
            const float G1i = microfacet::smithG1(alpha, wh, wi);

            // Compute the sample weight
            // (result / pdf(wi)) * cosine(wi) results in cancelling out of most of the terms
            // and we are just left with R * G1(wi)
            const Color weight = R * G1i;

            return BsdfSample{wi, weight};
        }

        std::string toString() const override
        {
            return tfm::format("RoughConductor[\n"
                               "  reflectance = %s,\n"
                               "  roughness = %s\n"
                               "]",
                               indent(m_reflectance), indent(m_roughness));
        }
    };

} // namespace lightwave

REGISTER_BSDF(RoughConductor, "roughconductor")
