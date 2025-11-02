#include <lightwave.hpp>

namespace lightwave
{
    class Sphere : public Shape
    {

        /**
         * @brief Constructs a surface event for a given position, used by @ref intersect to populate the @ref Intersection
         * and by @ref sampleArea to populate the @ref AreaSample .
         * @param surf The surface event to populate with texture coordinates, shading frame and area pdf
         * @param position The hitpoint (i.e., point in [-1,-1,0] to [+1,+1,0]), found via intersection or area sampling
         */

        inline void populate(SurfaceEvent &surf, const Point &position) const
        {
            surf.position = position;

            surf.frame.normal = (position - Point(0, 0, 0)).normalized();
            surf.frame.tangent = Frame(surf.frame.normal).tangent;
            surf.frame.bitangent = Frame(surf.frame.normal).bitangent;
            // using Frame to build the tangent and bitangent avoids the case when sample position is (0,0,1)
            // surf.frame.tangent = (Vector(0, 0, 1).cross(surf.frame.normal)).normalized();
            // surf.frame.bitangent = surf.frame.normal.cross(surf.frame.tangent);

            const float theta = atan2(surf.frame.normal.z(), surf.frame.normal.x());
            const float phi = acos(-surf.frame.normal.y());

            surf.uv = Point2((theta + M_PI) / (2 * M_PI), phi / M_PI);

            surf.pdf = 1 / (4 * Pi);
        }

    public:
        Point center;
        float radius;

        Sphere(const Properties &properties)
        {
            center = Point(0);
            radius = 1;
        }

        /**************************/
        /*   GEOMETRIC SOLUTION   */
        /**************************/
        /*
        bool intersect(const Ray &ray, Intersection &its, Sampler &rng) const override
        {
            // geometric solution
            float t;
            const Vector center_sr = Vector(ray.origin) - center;

            // squared distance from sphere center to ray center
            const float dist_center = center_sr.lengthSquared();

            // if ray is inside sphere
            if (dist_center <= 1)
            {
                t = radius - center_sr.length();
            }
            else
            {
                // distance from ray to the projected point
                const float dist_proj = abs(center_sr.dot(ray.direction));
                // squared distance from sphere center to ray
                const float dist_sphere = dist_center - dist_proj * dist_proj;

                if (dist_sphere > radius * radius)
                    return false;

                // distance from project point to the close intersction
                const float dist_intersection = sqrt(radius * radius - dist_sphere);
                t = dist_proj - dist_intersection;
            }
            if (t < Epsilon || t > its.t)
                return false;

            const Point position = ray(t);

            populate(its, position);

            return true;
        }
*/
        /***************************/
        /*   ANALYTICAL SOLUTION   */
        /***************************/

        bool intersect(const Ray &ray, Intersection &its, Sampler &rng) const override
        {
            // Compute the intersection of the ray with the sphere
            // ||r.o+t * r.d - s.c||^2 - s.R * s.R = 0
            Vector oc = ray.origin - center;
            float a = ray.direction.dot(ray.direction);
            float b = 2.0f * oc.dot(ray.direction);
            float c = oc.dot(oc) - radius * radius;
            float t;

            float discriminant = b * b - 4.0 * a * c;

            // if discriminant < 0, then no intersection
            if (discriminant < 0)
            {
                return false;
            }

            // Compute the two intersection points
            float t1 = (-b - sqrt(discriminant)) / (2.0f * a);
            float t2 = (-b + sqrt(discriminant)) / (2.0f * a);

            // Find the closest intersection point greater than epsilon
            if (t1 > Epsilon && t1 < its.t && t1 < t2)
            {
                t = t1;
            }
            else if (t2 > Epsilon && t2 < its.t)
            {
                t = t2;
            }
            else
            {
                return false;
            }

            // compute the hitpoint => r.o + t*r.d
            const Point position = ray(t);

            // update t
            its.t = t;

            // compute the shading frame, texture coordinates and area pdf (same as sampleArea)
            populate(its, position);

            return true;
        }

        Bounds getBoundingBox() const override
        {
            return Bounds(Point{-radius, -radius, -radius}, Point{+radius, +radius, +radius});
        }

        Point getCentroid() const override
        {

            return Point(0);
        }
        AreaSample sampleArea(Sampler &rng) const override
        {
            Vector uniform_sample_position = (squareToUniformSphere(rng.next2D()));
            AreaSample sample;
            populate(sample, Point{uniform_sample_position});

            return sample;
        }

        std::string toString() const override
        {
            return "Sphere[]";
        }
    };
}
REGISTER_SHAPE(Sphere, "sphere")