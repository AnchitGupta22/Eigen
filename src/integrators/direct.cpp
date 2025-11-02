#include <lightwave.hpp>

namespace lightwave
{

    class DirectIntegrator : public SamplingIntegrator
    {

    public:
        DirectIntegrator(const Properties &properties)
            : SamplingIntegrator(properties)
        {
        }

        Color Li(const Ray &ray, Sampler &rng) override
        {
            // find intersection in world coord
            Intersection its = m_scene->intersect(ray, rng);
            Color weight = Color(0);

            // a) Determine if the ray intersects any surfaces in the scene.
            if (its)
            {

                // b) If a surface intersection occurs, generate a new direction based on the BSDF
                // and update the ray’s weight by multiplying it by the sampled BSDF weight.
                weight += its.evaluateEmission();

                // if there is direct light, then trace direct light
                if (m_scene->hasLights())
                {
                    // sample direct light
                    const LightSample light_sample = m_scene->sampleLight(rng);

                    // check whether if it can be intersected. If so, we use NEE
                    const DirectLightSample direct_light = light_sample.light->sampleDirect(its.position, rng);
                    if (!light_sample.light->canBeIntersected())
                    {
                        // check direct light visibility
                        const bool occluded = m_scene->intersect(Ray(its.position, direct_light.wi), direct_light.distance, rng);
                        const BsdfEval bsdf_eval = its.evaluateBsdf(direct_light.wi);
                        if (!occluded && !bsdf_eval.isInvalid())
                        {
                            weight += bsdf_eval.value * direct_light.weight / light_sample.probability;
                        }
                    }
                }

                const BsdfSample bsdf_sample = its.sampleBsdf(rng);

                if (bsdf_sample.isInvalid())
                    return weight;

                const Ray second_ray = Ray(its.position, bsdf_sample.wi);
                // c) Trace a secondary ray in the direction determined by the BSDF sample.
                Intersection second_ins = m_scene->intersect(second_ray, rng);
                Color second_light_weight;
                if (!second_ins)
                {
                    // d) If this secondary ray escapes the scene (i.e., it doesn’t hit any other surfaces), multiply its weight with
                    // the background’s emission (you should use the evaluateBackground function from m_scene for this) and
                    // return the ray’s contribution.
                    second_light_weight = m_scene->evaluateBackground((second_ray.direction)).value;
                }
                else
                {
                    second_light_weight = second_ins.evaluateEmission();
                }
                weight += second_light_weight * bsdf_sample.weight;
                return weight;
            }
            return m_scene->evaluateBackground((ray.direction)).value;
        }

        std::string toString() const override
        {
            return tfm::format(
                "DirectIntegrator[\n"
                "  sampler = %s,\n"
                "  image = %s,\n"
                "]",
                indent(m_sampler),
                indent(m_image));
        }
    };

} // namespace lightwave

REGISTER_INTEGRATOR(DirectIntegrator, "direct")