#include <lightwave.hpp>

namespace lightwave
{

    class Bloom final : public Postprocess
    {
    public:
        Image m_brightness;
        Image m_blur;
        int iter;
        Bloom(const Properties &properties) : Postprocess(properties)
        {
            iter = properties.get<int>("iterations");
        }

        Color checkBrightness(Color v)
        {
            float brightness = v.r() * 0.2126f + v.g() * 0.7152f + v.b() * 0.0722f;
            Color bright_color;

            if (brightness > 0.95f)
            {
                bright_color = v;
            }
            else
            {
                bright_color = Color(0.0f);
            }

            return bright_color;
        }

        Color box_1D(Image &image, Point2i pixel, int N, int stride)
        {
            int x = pixel.x(), y = pixel.y();
            const int width = image.resolution().x();
            const int height = image.resolution().y();

            Point2i pixel_curr, pixel_prev, pixel_next;
            Color p_curr, p_prev, p_next;

            // checking if this function is called in horizontal pass (stride == 1) or vertical pass
            if (stride == 1)
            {
                pixel_curr = Point2i(x, y), pixel_prev = Point2i(x, y - stride), pixel_next = Point2i(x, y + stride);
                if (y == 0)
                {
                    p_prev = Color(0.0f);
                    p_curr = image.get(pixel_curr);
                    p_next = image.get(pixel_next);
                }
                else if (y == (width - 1))
                {
                    p_prev = image.get(pixel_prev);
                    p_curr = image.get(pixel_curr);
                    p_next = Color(0.0f);
                }
                else
                {
                    p_prev = image.get(pixel_prev);
                    p_curr = image.get(pixel_curr);
                    p_next = image.get(pixel_next);
                }
            }
            else
            {
                pixel_curr = Point2i(x, y), pixel_prev = Point2i(x - 1, y), pixel_next = Point2i(x + 1, y);
                if (x == 0)
                {
                    p_prev = Color(0.0f);
                    p_curr = image.get(pixel_curr);
                    p_next = image.get(pixel_next);
                }
                else if (x == (height - 1))
                {
                    p_prev = image.get(pixel_prev);
                    p_curr = image.get(pixel_curr);
                    p_next = Color(0.0f);
                }
                else
                {
                    p_prev = image.get(pixel_prev);
                    p_curr = image.get(pixel_curr);
                    p_next = image.get(pixel_next);
                }
            }

            return (p_prev * 0.25f + p_curr * 0.50f + p_next * 0.25f);
            // return (p_prev + p_curr + p_next) / N;
        }

        void execute()
        {
            // set proper resolution and allocate memory to output, brightness, blur images
            m_output->initialize(m_input->resolution());
            m_brightness.initialize(m_input->resolution());
            m_blur.initialize(m_input->resolution());

            // extract the bright points from input image
            for (auto pixel : m_input->bounds())
            {
                Color v = m_input->get(pixel);
                m_brightness.get(pixel) = checkBrightness(v);
            }

            int N = 3; // box filter size
            int stride;

            // horizontal pass
            stride = 1;
            for (auto pixel : m_brightness.bounds())
            {
                m_blur.get(pixel) = box_1D(m_brightness, pixel, N, stride);
            }

            //  vertical pass
            stride = m_blur.resolution().x();
            for (auto pixel : m_blur.bounds())
            {
                m_blur.get(pixel) = box_1D(m_blur, pixel, N, stride);
            }

            for (int i = 0; i < iter; i++)
            {
                // horizontal pass
                stride = 1;
                for (auto pixel : m_blur.bounds())
                {
                    m_blur.get(pixel) = box_1D(m_blur, pixel, N, stride);
                    assert_finite(m_blur.get(pixel), {
                        logger(EError, " Color: [%s, %s, %s]", m_blur.get(pixel).r(), m_blur.get(pixel).g(),
                               m_blur.get(pixel).b());
                        logger(EError, "pixel x:%d", pixel.x(), ", y: %d", pixel.y());
                    });
                }

                //  vertical pass
                stride = m_blur.resolution().x();
                for (auto pixel : m_blur.bounds())
                {
                    m_blur.get(pixel) = box_1D(m_blur, pixel, N, stride);
                    assert_finite(m_blur.get(pixel), {
                        logger(EError, " Color: [%s, %s, %s]", m_blur.get(pixel).r(), m_blur.get(pixel).g(),
                               m_blur.get(pixel).b());
                        logger(EError, "pixel x:%d", pixel.x(), ", y: %d", pixel.y());
                    });
                }
            }

            // add input and blur images
            for (auto pixel : m_output->bounds())
            {
                Color a = m_input->get(pixel);
                Color b = m_blur.get(pixel);
                m_output->get(pixel) = a + b;
                // m_output->get(pixel) = m_brightness.get(pixel);
            }

            // save output image
            m_output->save();
        }

        /// @brief An optional textual representation of this class, which can be useful for debugging.
        std::string
        toString() const override
        {
            return tfm::format(
                "Bloom[\n"
                "  m_input = %s,\n"
                "  m_output = %s,\n"
                "]",
                indent(m_input),
                indent(m_output));
        }
    };

} // namespace lightwave
REGISTER_POSTPROCESS(Bloom, "bloom")