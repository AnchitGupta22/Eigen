#include <lightwave.hpp>

namespace lightwave
{

    class Diffuse : public Bsdf
    {
        ref<Texture> m_albedo;

    public:
        Diffuse(const Properties &properties)
        {
            m_albedo = properties.get<Texture>("albedo");
        }

        BsdfSample sample(const Point2 &uv, const Vector &wo,
                          Sampler &rng) const override
        {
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

                return BsdfSample{-wi, m_albedo->evaluate(uv)};
            }

            return BsdfSample{wi, m_albedo->evaluate(uv)};
        }

        BsdfEval evaluate(const Point2 &uv, const Vector &wo,
                          const Vector &wi) const override
        {

            // Handle the case when wi and wo are not in the same hemisphere, which only happens when wi<0, wo>0?
            if (!Frame::sameHemisphere(wi, wo))
            {
                return BsdfEval::invalid();
            }
            return BsdfEval{m_albedo->evaluate(uv) * InvPi * (Frame::absCosTheta(wi))};
        }

        // simply return the albedo for image denoise
        Color albedo(const Point2 &uv) const override
        {
            return m_albedo->evaluate(uv);
        }

        std::string toString() const override
        {
            return tfm::format("Diffuse[\n"
                               "  albedo = %s\n"
                               "]",
                               indent(m_albedo));
        }
    };

} // namespace lightwave

REGISTER_BSDF(Diffuse, "diffuse")
