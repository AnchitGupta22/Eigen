#include <lightwave.hpp>

namespace lightwave
{

    class EnvironmentMap final : public BackgroundLight
    {
        /// @brief The texture to use as background
        ref<Texture> m_texture;

        /// @brief An optional transform from local-to-world space
        ref<Transform> m_transform;

    public:
        EnvironmentMap(const Properties &properties)
        {
            m_texture = properties.getChild<Texture>();
            m_transform = properties.getOptionalChild<Transform>();
        }

        BackgroundLightEval
        evaluate(const Vector &direction) const override
        {
            Vector2 warped = Vector2(0, 0);

            // * if (m_transform) { transform direction vector from world to local
            // coordinates }
            // * find the corresponding pixel coordinate for the given local
            // direction

            Vector trans_direction = direction;

            if (m_transform)
            {
                trans_direction = m_transform->inverse(direction).normalized();
            }

            const float phi = atan2(-trans_direction.z(), trans_direction.x());
            const float theta = acos(trans_direction.y());
            warped[0] = (phi + Pi) / (2 * Pi);
            warped[1] = theta / Pi;

            return {
                .value = m_texture->evaluate(warped),
            };
        }

        Point2 converse_to_uv(const Vector &direction) const
        {
            Vector2 warped = Vector2(0, 0);

            const float phi = atan2(-direction.z(), direction.x());
            const float theta = acos(direction.y());
            warped[0] = (phi + Pi) / (2 * Pi);
            warped[1] = theta / Pi;

            return warped;
        }

        DirectLightSample sampleDirect(const Point &origin,
                                       Sampler &rng) const override
        {
            // uniform sampling method
            // Vector direction = squareToUniformSphere(rng.next2D());
            // auto E = evaluate(direction);
            // return {
            //     .wi = direction,
            //     .weight = E.value / Inv4Pi,
            //     .distance = Infinity,
            // };

            // improved sampling method
            // STEP1: sample from piecewise constance distribution
            const auto sample = m_texture->sample_2d(rng.next2D());
            const Point2 uv = std::get<0>(sample);
            const float pdf = std::get<1>(sample);

            if (pdf == 0.f)
            {
                return DirectLightSample::invalid();
            }

            // STEP2: transform the sample and pdf to unit sphere
            const float theta = uv[1] * Pi;
            const float phi = uv[0] * 2 * Pi - Pi;

            const float cos_theta = cos(theta);
            const float sin_theta = sin(theta);
            const float cos_phi = cos(phi);
            const float sin_phi = sin(phi);

            if (sin_theta == 0.f)
            {
                return DirectLightSample::invalid();
            }

            // inverse mapping from unit sphere to uv
            const Vector direction = Vector{
                sin_theta * cos_phi,
                cos_theta,
                -sin_theta * sin_phi};

            // const Point2 warped = converse_to_uv(direction);
            // if (warped == uv)
            // {
            //     logger(EInfo, "warped == uv");
            // }
            // else
            // {
            //     logger(EInfo, "warped != uv %d %d", warped, uv);
            // }

            const float pdf_sphere = pdf / (2 * Pi * Pi * sin_theta);
            auto E = evaluate(direction);

            return {
                .wi = direction,
                .weight = E.value / pdf_sphere,
                .distance = Infinity,
            };
        }

        bool canBeIntersected() const override { return false; }

        std::string toString() const override
        {
            return tfm::format("EnvironmentMap[\n"
                               "  texture = %s,\n"
                               "  transform = %s\n"
                               "]",
                               indent(m_texture), indent(m_transform));
        }
    };

} // namespace lightwave

REGISTER_LIGHT(EnvironmentMap, "envmap")

// #include <lightwave.hpp>

// namespace lightwave
// {

//     class EnvironmentMap final : public BackgroundLight
//     {
//         /// @brief The texture to use as background
//         ref<Texture> m_texture;

//         /// @brief An optional transform from local-to-world space
//         ref<Transform> m_transform;

//     public:
//         EnvironmentMap(const Properties &properties)
//         {
//             m_texture = properties.getChild<Texture>();
//             m_transform = properties.getOptionalChild<Transform>();
//         }

//         BackgroundLightEval evaluate(const Vector &direction) const override
//         {
//             Vector2 warped = Vector2(0, 0);

//             // hints:
//             // * if (m_transform) { transform direction vector from world to local
//             // coordinates }
//             // * find the corresponding pixel coordinate for the given local
//             // direction

//             Vector trans_direction = direction;

//             if (m_transform)
//             {
//                 trans_direction = m_transform->inverse(direction).normalized();
//             }

//             const float phi = atan2(-trans_direction.z(), trans_direction.x());
//             const float theta = acos(trans_direction.y());
//             warped[0] = (phi + Pi) / (2 * Pi);
//             warped[1] = theta / Pi;

//             return {
//                 .value = m_texture->evaluate(warped),
//             };
//         }

//         DirectLightSample sampleDirect(const Point &origin,
//                                        Sampler &rng) const override
//         {
//             Vector direction = squareToUniformSphere(rng.next2D());
//             auto E = evaluate(direction);

//             // implement better importance sampling here, if you ever need it
//             // (useful for environment maps with bright tiny light sources, like the
//             // sun for example)

//             return {
//                 .wi = direction,
//                 .weight = E.value / Inv4Pi,
//                 .distance = Infinity,
//             };
//         }

//         std::string toString() const override
//         {
//             return tfm::format("EnvironmentMap[\n"
//                                "  texture = %s,\n"
//                                "  transform = %s\n"
//                                "]",
//                                indent(m_texture), indent(m_transform));
//         }
//     };

// } // namespace lightwave

// REGISTER_LIGHT(EnvironmentMap, "envmap")
