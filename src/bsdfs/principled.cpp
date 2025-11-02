#include <lightwave.hpp>

#include "fresnel.hpp"
#include "microfacet.hpp"

namespace lightwave
{

    struct DiffuseLobe
    {
        Color color;

        BsdfEval evaluate(const Vector &wo, const Vector &wi) const
        {
            // hints:
            // * copy your diffuse bsdf evaluate here
            // * you do not need to query a texture, the albedo is given by `color`
            if (!Frame::sameHemisphere(wi, wo))
            {
                return BsdfEval::invalid();
            }
            return BsdfEval{color * InvPi * (Frame::absCosTheta(wi))};
        }

        BsdfSample sample(const Vector &wo, Sampler &rng) const
        {
            // hints:
            // * copy your diffuse bsdf evaluate here
            // * you do not need to query a texture, the albedo is given by `color`
            // sample a ray from cosine-weighted sampling
            const Vector wi = squareToCosineHemisphere(rng.next2D()).normalized();
            const float cos_theta = Frame::absCosTheta(wi);
            // const Color reflected_weight = m_albedo->evaluate(uv) / Pi;
            // const float pdf = cosineHemispherePdf(wi);

            if (cos_theta < 0.f)
            {
                return BsdfSample::invalid();
            }

            if (!Frame::sameHemisphere(wi, wo))
            {

                return BsdfSample{-wi, color};
            }

            return BsdfSample{wi, color};
        }
    };

    struct MetallicLobe
    {
        float alpha;
        Color color;

        BsdfEval evaluate(const Vector &wo, const Vector &wi) const
        {
            // hints:
            // * copy your roughconductor bsdf evaluate here
            // * you do not need to query textures
            // * the reflectance is given by `color'
            // * the variable `alpha' is already provided for you

            // Compute the microfacet normal from wi and wo
            const Vector wh = (wi + wo).normalized();

            // Compute the reflectance color
            const Color R = color;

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

        BsdfSample sample(const Vector &wo, Sampler &rng) const
        {
            // hints:
            // * copy your roughconductor bsdf sample here
            // * you do not need to query textures
            // * the reflectance is given by `color'
            // * the variable `alpha' is already provided for you

            // Sample a microfacet normal
            const Vector wh = microfacet::sampleGGXVNDF(alpha, wo, rng.next2D()).normalized();

            // Compute the reflected direction
            const Vector wi = reflect(wo, wh);

            // Compute the reflectance color
            const Color R = color;

            // Smith masking-shadowing function for the incident direction
            const float G1i = microfacet::smithG1(alpha, wh, wi);

            // Compute the sample weight
            // (result / pdf(wi)) * cosine(wi) results in cancelling out of most of the terms
            // and we are just left with R * G1(wi)
            const Color weight = R * G1i;

            return BsdfSample{wi, weight};
        }
    };

    class Principled : public Bsdf
    {
        ref<Texture> m_baseColor;
        ref<Texture> m_roughness;
        ref<Texture> m_metallic;
        ref<Texture> m_specular;

        struct Combination
        {
            float diffuseSelectionProb;
            DiffuseLobe diffuse;
            MetallicLobe metallic;
        };

        Combination combine(const Point2 &uv, const Vector &wo) const
        {
            const auto baseColor = m_baseColor->evaluate(uv);
            const auto alpha = std::max(float(1e-3), sqr(m_roughness->scalar(uv)));
            const auto specular = m_specular->scalar(uv);
            const auto metallic = m_metallic->scalar(uv);
            const auto F =
                specular * schlick((1 - metallic) * 0.08f, Frame::cosTheta(wo));

            const DiffuseLobe diffuseLobe = {
                .color = (1 - F) * (1 - metallic) * baseColor,
            };
            const MetallicLobe metallicLobe = {
                .alpha = alpha,
                .color = F * Color(1) + (1 - F) * metallic * baseColor,
            };

            const auto diffuseAlbedo = diffuseLobe.color.mean();
            const auto totalAlbedo =
                diffuseLobe.color.mean() + metallicLobe.color.mean();
            return {
                .diffuseSelectionProb =
                    totalAlbedo > 0 ? diffuseAlbedo / totalAlbedo : 1.0f,
                .diffuse = diffuseLobe,
                .metallic = metallicLobe,
            };
        }

    public:
        Principled(const Properties &properties)
        {
            m_baseColor = properties.get<Texture>("baseColor");
            m_roughness = properties.get<Texture>("roughness");
            m_metallic = properties.get<Texture>("metallic");
            m_specular = properties.get<Texture>("specular");
        }

        BsdfEval evaluate(const Point2 &uv, const Vector &wo,
                          const Vector &wi) const override
        {
            const auto combination = combine(uv, wo);

            // hint: evaluate `combination.diffuse` and `combination.metallic` and
            // combine their results

            // Evaluate diffuse and metallic lobes
            const BsdfEval diffuseEval = combination.diffuse.evaluate(wo, wi);
            const BsdfEval metallicEval = combination.metallic.evaluate(wo, wi);

            // Combine the results
            return BsdfEval{diffuseEval.value + metallicEval.value};
        }

        BsdfSample sample(const Point2 &uv, const Vector &wo,
                          Sampler &rng) const override
        {
            const auto combination = combine(uv, wo);

            // hint: sample either `combination.diffuse` (probability
            // `combination.diffuseSelectionProb`) or `combination.metallic`

            // Sample either diffuse or metallic lobe based on probability
            // LESS: handle the case when diffuseSelectionProb = rng.next()=0, which causes NAN
            if (rng.next() < combination.diffuseSelectionProb)
            {
                //  Sample diffuse lobe
                const BsdfSample diffuseSample = combination.diffuse.sample(wo, rng);

                return BsdfSample{diffuseSample.wi, diffuseSample.weight / combination.diffuseSelectionProb};
            }
            else
            {
                //  Sample metallic lobe
                const BsdfSample metallicSample = combination.metallic.sample(wo, rng);

                return BsdfSample{metallicSample.wi, metallicSample.weight / (1.0f - combination.diffuseSelectionProb)};
            }
        }

        // simply return the albedo for image denoise
        Color albedo(const Point2 &uv) const override
        {
            return m_baseColor->evaluate(uv);
        }

        std::string toString() const override
        {
            return tfm::format("Principled[\n"
                               "  baseColor = %s,\n"
                               "  roughness = %s,\n"
                               "  metallic  = %s,\n"
                               "  specular  = %s,\n"
                               "]",
                               indent(m_baseColor), indent(m_roughness),
                               indent(m_metallic), indent(m_specular));
        }
    };

} // namespace lightwave

REGISTER_BSDF(Principled, "principled")
