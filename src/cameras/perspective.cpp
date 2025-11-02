#include <lightwave.hpp>

namespace lightwave
{

    /**
     * @brief A perspective camera with a given field of view angle and transform.
     *
     * In local coordinates (before applying m_transform), the camera looks in positive z direction [0,0,1].
     * Pixels on the left side of the image ( @code normalized.x < 0 @endcode ) are directed in negative x
     * direction ( @code ray.direction.x < 0 ), and pixels at the bottom of the image ( @code normalized.y < 0 @endcode )
     * are directed in negative y direction ( @code ray.direction.y < 0 ).
     */
    class Perspective : public Camera
    {
    public:
        float aspect_ratio, fov, scale, right, left, top, bottom;
        std::string fov_axis;

        Perspective(const Properties &properties)
            : Camera(properties)
        {
            fov = properties.get<float>("fov");
            aspect_ratio = (float)m_resolution.x() / (float)m_resolution.y();
            scale = tan(fov * 0.5 * M_PI / 180);
            fov_axis = properties.get<std::string>("fovAxis");
        }

        CameraSample sample(const Point2 &normalized, Sampler &rng) const override
        {
            // camera coordinates
            float Px, Py;

            // checking w.r.t which axis is the FOV given in the scene xml file
            if (fov_axis.compare("x") == 0)
            {
                Px = normalized.x() * scale;
                Py = normalized.y() * scale * (1 / aspect_ratio);
            }
            else
            {
                Px = normalized.x() * scale * aspect_ratio;
                Py = normalized.y() * scale;
            }

            // Create ray and origin
            Vector ray_dir = Vector(Px, Py, 1.0f); // ray direction
            Point origin = Point(0.f, 0.f, 0.f);   // origin of ray

            // apply transformations to ray direction and origin
            ray_dir = m_transform->apply(ray_dir);
            origin = m_transform->apply(origin);

            // normalizing the ray direction
            ray_dir = (ray_dir).normalized();

            return CameraSample{
                .ray = Ray(origin, ray_dir),
                .weight = Color(1.0f)};
        }

        std::string toString() const override
        {
            return tfm::format(
                "Perspective[\n"
                "  width = %d,\n"
                "  height = %d,\n"
                "  transform = %s,\n"
                "]",
                m_resolution.x(),
                m_resolution.y(),
                indent(m_transform));
        }
    };

}

REGISTER_CAMERA(Perspective, "perspective")