#include <lightwave.hpp>

namespace lightwave
{
    class PathTracingIntegrator : public SamplingIntegrator
    {
    public:
        int max_depth; // default maximum depth for recursion

        PathTracingIntegrator(const Properties &properties)
            : SamplingIntegrator(properties)
        {
            max_depth = properties.get<int>("depth");
        }

        Color Li(const Ray &initial_ray, Sampler &rng) override
        {
            Color weight = Color(0);
            Color thoughput = Color(1);
            Ray ray = initial_ray;
            bool hitSpecular = false;

            for (int depth = 0; depth < max_depth; ++depth)
            {
                Intersection its = m_scene->intersect(ray, rng);

                if (!its)
                {
                    if (depth == 0 || hitSpecular)
                    {
                        // const LightSample light_sample = m_scene->sampleLight(rng);
                        // const DirectLightSample direct_light = light_sample.light->sampleDirect(its.position, rng);
                        // weight += direct_light.weight;
                        weight += m_scene->evaluateBackground(ray.direction).value * thoughput;
                    }
                    // weight += m_scene->evaluateBackground(ray.direction).value * thoughput;
                    break;
                }

                weight += its.evaluateEmission() * thoughput;

                // at the last step of depth, no need to do NEE and sample bsdf
                if (depth >= max_depth - 1)
                    break;

                if (its.instance->bsdf())
                    hitSpecular = its.instance->bsdf()->isSpecular;

                if (!hitSpecular)
                {
                    if (m_scene->hasLights() && depth < max_depth - 1)
                    {
                        const LightSample light_sample = m_scene->sampleLight(rng);
                        const DirectLightSample direct_light = light_sample.light->sampleDirect(its.position, rng);
                        if (!light_sample.light->canBeIntersected())
                        {
                            const bool occluded = m_scene->intersect(Ray(its.position, direct_light.wi), direct_light.distance, rng);
                            const BsdfEval bsdf_eval = its.evaluateBsdf(direct_light.wi);
                            if (!occluded && !bsdf_eval.isInvalid())
                            {
                                weight += bsdf_eval.value * direct_light.weight * thoughput / light_sample.probability;
                            }
                        }
                    }
                }

                const BsdfSample bsdf_sample = its.sampleBsdf(rng);

                if (bsdf_sample.isInvalid())
                    break;
                const Ray second_ray = Ray(its.position, bsdf_sample.wi);
                thoughput *= bsdf_sample.weight;
                ray = second_ray;

                // NOTE: use assert_finite for easier debug
                // assert_finite(bsdf_sample.weight, {
                //     logger(EError, " BSDF:", bsdf_sample.weight);
                // });
            }

            return weight;
        }

        std::string
        toString() const override
        {
            return tfm::format(
                "PathTracingIntegrator[\n"
                "  sampler = %s,\n"
                "  image = %s,\n"
                "]");
        }
    };

} // namespace lightwave

REGISTER_INTEGRATOR(PathTracingIntegrator, "pathtracer")

// #include <lightwave.hpp>

// namespace lightwave
// {
//     class PathTracingIntegrator : public SamplingIntegrator
//     {
//     public:
//         int max_depth; // default maximum depth for recursion

//         PathTracingIntegrator(const Properties &properties)
//             : SamplingIntegrator(properties)
//         {
//             max_depth = properties.get<int>("depth");
//         }

//         Color Li(const Ray &initial_ray, Sampler &rng) override
//         {
//             Color weight = Color(0);
//             Color contribution_bsdf = Color(1);
//             Ray ray = initial_ray;

//             for (int depth = 0; depth < max_depth; ++depth)
//             {
//                 Intersection its = m_scene->intersect(ray, rng);

//                 if (!its)
//                 {
//                     // Terminate the loop if there is no intersection
//                     weight += m_scene->evaluateBackground(ray.direction).value * contribution_bsdf;
//                     break;
//                 }

//                 weight += its.evaluateEmission() * contribution_bsdf;

//                 // at the last step of depth, no need to do NEE and sample bsdf
//                 if (depth >= max_depth - 1)
//                     break;

//                 if (m_scene->hasLights() && depth < max_depth - 1)
//                 {
//                     const LightSample light_sample = m_scene->sampleLight(rng);
//                     const DirectLightSample direct_light = light_sample.light->sampleDirect(its.position, rng);

//                     if (!light_sample.light->canBeIntersected())
//                     {
//                         // if (!direct_light.isInvalid())
//                         const bool occluded = m_scene->intersect(Ray(its.position, direct_light.wi), direct_light.distance, rng);
//                         const BsdfEval bsdf_eval = its.evaluateBsdf(direct_light.wi);

//                         if (!occluded && !bsdf_eval.isInvalid())
//                         {
//                             weight += bsdf_eval.value * direct_light.weight * contribution_bsdf / light_sample.probability;
//                         }
//                     }
//                 }

//                 const BsdfSample bsdf_sample = its.sampleBsdf(rng);

//                 if (bsdf_sample.isInvalid())
//                     break;

//                 const Ray second_ray = Ray(its.position, bsdf_sample.wi);
//                 // NOTE: use assert_finite for easier debug
//                 // assert_finite(bsdf_sample.weight, {
//                 //     logger(EError, " BSDF:", bsdf_sample.weight);
//                 // });
//                 contribution_bsdf *= bsdf_sample.weight;
//                 ray = second_ray;
//             }

//             return weight;
//         }

//         std::string toString() const override
//         {
//             return tfm::format(
//                 "PathTracingIntegrator[\n"
//                 "  sampler = %s,\n"
//                 "  image = %s,\n"
//                 "]");
//         }
//     };

// } // namespace lightwave

// REGISTER_INTEGRATOR(PathTracingIntegrator, "pathtracer")
