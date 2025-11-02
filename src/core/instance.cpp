#include <lightwave/core.hpp>
#include <lightwave/instance.hpp>
#include <lightwave/registry.hpp>
#include <lightwave/sampler.hpp>

namespace lightwave
{

    void Instance::transformFrame(SurfaceEvent &surf) const
    {
        /* if (m_transform)
        {
            // transform the surface info from local space (object space) to world space
            surf.position = m_transform->apply(surf.position);
            surf.frame.tangent = m_transform->apply(surf.frame.tangent).normalized();
            surf.frame.bitangent = m_transform->apply(surf.frame.bitangent).normalized();

            // adjusting the bitangent keeping the same direction for the tangent

            if (m_flipNormal)
            {
                // direction of bitangent flipped
                surf.frame.bitangent = -surf.frame.bitangent;
            }

            // calculating new normal
            surf.frame.normal = surf.frame.tangent.cross(surf.frame.bitangent).normalized();
            // surf.frame.bitangent = (bitangent_w - bitangent_w.dot(surf.frame.tangent) * surf.frame.tangent).normalized();

            // reprojection (creating orthonormal Tangent and Bitangent from the Normal in world space)
            surf.frame = Frame(surf.frame.normal);
        } */

        if (m_transform)
        {
            // transform the surface info from local space (object space) to world space
            surf.position = m_transform->apply(surf.position);
            surf.frame.tangent = m_transform->apply(surf.frame.tangent);
            surf.frame.bitangent = m_transform->apply(surf.frame.bitangent);
            // adjusting the bitangent keeping the same direction for the tangent

            if (m_flipNormal)
            {
                // direction of bitangent flipped
                surf.frame.bitangent = -surf.frame.bitangent;
            }

            const float scale = (surf.frame.tangent.cross(surf.frame.bitangent)).length();

            surf.frame.tangent = surf.frame.tangent.normalized();
            surf.frame.bitangent = surf.frame.bitangent.normalized();

            surf.pdf /= scale;

            // Apply normal mapping if a normal texture is provided
            if (m_normal)
            {
                // Sample the normal from the normal texture
                Color normalMap = m_normal->evaluate(surf.uv);

                // Transform the normal map from texture space to world space
                normalMap = 2.0 * normalMap - Color(1.0, 1.0, 1.0); // Unpack from [0, 1] to [-1, 1]

                // Adjust the normal using the tangent and bitangent from the geometry
                surf.frame.normal = (normalMap.r() * surf.frame.tangent +
                                     normalMap.g() * surf.frame.bitangent +
                                     normalMap.b() * surf.frame.normal)
                                        .normalized();
            }
            else
            {
                // calculating new normal without normal mapping
                surf.frame.normal = surf.frame.tangent.cross(surf.frame.bitangent).normalized();
            }

            // reprojection (creating orthonormal Tangent and Bitangent from the Normal in world space)
            surf.frame = Frame(surf.frame.normal);
        }
    }

    bool Instance::intersect(const Ray &worldRay, Intersection &its, Sampler &rng) const
    {
        its.alphaMasking = m_alpha.get();

        if (!m_transform)
        {
            // fast path, if no transform is needed
            Ray localRay = worldRay;
            if (m_shape->intersect(localRay, its, rng))
            {
                its.instance = this;
            }
            return false;
        }

        const float previousT = its.t;
        Ray localRay;

        localRay = m_transform->inverse(worldRay);

        // scale the its.t into local space since we need to check the previous intersection
        //(which is in world space) to find the closest intersection
        const float scale = localRay.direction.length();
        its.t *= scale;

        localRay.direction = localRay.direction.normalized();

        const bool wasIntersected = m_shape->intersect(localRay, its, rng);

        if (wasIntersected)
        {

            // convert back to the world space
            its.t = (m_transform->apply(its.position) - worldRay.origin).length();
            its.instance = this;
            transformFrame(its);
            return true;
        }
        else
        {
            its.t = previousT;
            return false;
        }
    }

    Bounds Instance::getBoundingBox() const
    {
        if (!m_transform)
        {
            // fast path
            return m_shape->getBoundingBox();
        }

        const Bounds untransformedAABB = m_shape->getBoundingBox();
        if (untransformedAABB.isUnbounded())
        {
            return Bounds::full();
        }

        Bounds result;
        for (int point = 0; point < 8; point++)
        {
            Point p = untransformedAABB.min();
            for (int dim = 0; dim < p.Dimension; dim++)
            {
                if ((point >> dim) & 1)
                {
                    p[dim] = untransformedAABB.max()[dim];
                }
            }
            p = m_transform->apply(p);
            result.extend(p);
        }
        return result;
    }

    Point Instance::getCentroid() const
    {
        if (!m_transform)
        {
            // fast path
            return m_shape->getCentroid();
        }

        return m_transform->apply(m_shape->getCentroid());
    }

    AreaSample Instance::sampleArea(Sampler &rng) const
    {
        AreaSample sample = m_shape->sampleArea(rng);
        transformFrame(sample);

        return sample;
    }

}

REGISTER_CLASS(Instance, "instance", "default")
