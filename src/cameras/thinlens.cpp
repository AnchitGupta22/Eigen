#include <lightwave.hpp>

namespace lightwave
{

    /**
     * @brief A thin lens camera with a given field of view angle, aperture size, and transform.
     *
     * In local coordinates (before applying m_transform), the camera looks in positive z direction [0,0,1].
     * Pixels on the left side of the image ( @code normalized.x < 0 @endcode ) are directed in negative x
     * direction ( @code ray.direction.x < 0 ), and pixels at the bottom of the image ( @code normalized.y < 0 @endcode )
     * are directed in negative y direction ( @code ray.direction.y < 0 ).
     */
    class ThinLens : public Camera
    {
    public:
        float aspect_ratio, fov, scale, lens_radius, focal_length;
        std::string fov_axis;

        ThinLens(const Properties &properties)
            : Camera(properties)
        {
            fov = properties.get<float>("fov");
            aspect_ratio = (float)m_resolution.x() / (float)m_resolution.y();
            scale = tan(fov * 0.5 * M_PI / 180);
            fov_axis = properties.get<std::string>("fovAxis");

            lens_radius = properties.get<float>("lensRadius");   // new
            focal_length = properties.get<float>("focalLength"); // new
        }

        CameraSample sample(const Point2 &normalized, Sampler &rng) const override
        {
            // Sample a point on the lens
            float lens_u = rng.next();
            float lens_v = rng.next();

            Point disk = sampleDiskConcentric({lens_u, lens_v});
            Point lens_point;
            lens_point.x() = lens_radius * disk.x();
            lens_point.y() = lens_radius * disk.y();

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

            // Apply transformations to ray direction and origin
            ray_dir = m_transform->apply(ray_dir);
            origin = m_transform->apply(origin);

            // Calculate focal point using focal length
            Point focal_point = origin + focal_length * ray_dir;

            // Offset the ray origin based on the lens point
            origin.x() = origin.x() + lens_point.x();
            origin.y() = origin.y() + lens_point.y();

            // Calculate new direction after considering the lens point
            ray_dir = (focal_point - origin).normalized();

            return CameraSample{
                .ray = Ray(origin, ray_dir),
                .weight = Color(1.0f)};
        }

        std::string toString() const override
        {
            return tfm::format(
                "ThinLens[\n"
                "  width = %d,\n"
                "  height = %d,\n"
                "  transform = %s,\n"
                "  lensRadius = %f,\n"
                "  focalLength = %f,\n"
                "]",
                m_resolution.x(),
                m_resolution.y(),
                indent(m_transform),
                lens_radius,
                focal_length);
        }

    private:
        Point sampleDiskConcentric(const Point2 &sample) const
        {
            float r = sqrt(sample.x());
            float theta = 2.0 * M_PI * sample.y();
            return Point(r * cos(theta), r * sin(theta), 0.0);
        }
    };

} // namespace lightwave

REGISTER_CAMERA(ThinLens, "thinlens")