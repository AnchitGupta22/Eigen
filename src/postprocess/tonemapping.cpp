#include <lightwave.hpp>

namespace lightwave
{

    class Tonemapping final : public Postprocess
    {
    public:
        int choice;
        Tonemapping(const Properties &properties) : Postprocess(properties)
        {
            choice = properties.get<int>("algo_choice");
        }
        Color change_luminance(Color c_in, float l_out)
        {
            float l_in = c_in.luminance();
            return (c_in * (l_out / l_in));
        }
        // Tonemapping function with seven different methods
        Color tonemap(Color v, float max_white, int choice)
        {
            Color output_color;
            switch (choice)
            {
            // Reinhard tonemapping
            case 1:
            {
                output_color = v / (v + 1.0f);
                break;
            }
            // Uncharted 2 Tonemapping
            case 2:
            {
                float A = 0.15f;
                float B = 0.50f;
                float C = 0.10f;
                float D = 0.20f;
                float E = 0.02f;
                float F = 0.30f;

                float exposure_bias = 2.0f;
                Color x = v * exposure_bias;
                Color curr = ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;

                Color w = Color(11.2f);
                Color white_scale = Color(1.0f) / (((w * (A * w + C * B) + D * E) / (w * (A * w + B) + D * F)) - E / F);

                output_color = curr * white_scale;
                break;
            }
            // ACES tonemapping
            case 3:
            {
                Matrix3x3 m1 =
                    {
                        0.59719f, 0.35458f, 0.04823f,
                        0.07600f, 0.90834f, 0.01566f,
                        0.02840f, 0.13383f, 0.83777f};

                Matrix3x3 m2 =
                    {
                        1.60475f, -0.53108f, -0.07367f,
                        -0.10208f, 1.10813f, -0.00605f,
                        -0.00327f, -0.07276f, 1.07602f};

                float x = m1(0, 0) * v[0] + m1(0, 1) * v[1] + m1(0, 2) * v[2];
                float y = m1(1, 0) * v[1] + m1(1, 1) * v[1] + m1(1, 2) * v[2];
                float z = m1(2, 0) * v[1] + m1(2, 1) * v[1] + m1(2, 2) * v[2];

                v = Color(x, y, z);

                Color a = v * (v + 0.0245786f) - 0.000090537f;
                Color b = v * (0.983729f * v + 0.4329510f) + 0.238081f;
                v = a / b;

                x = m2(0, 0) * v[0] + m2(0, 1) * v[1] + m2(0, 2) * v[2];
                y = m2(1, 0) * v[1] + m2(1, 1) * v[1] + m2(1, 2) * v[2];
                z = m2(2, 0) * v[1] + m2(2, 1) * v[1] + m2(2, 2) * v[2];

                output_color = Color(x, y, z);
                break;
            }
            // ACES worse fit tonemapping
            case 4:
            {
                // v *= 0.6f;
                float a = 2.51f;
                float b = 0.03f;
                float c = 2.43f;
                float d = 0.59f;
                float e = 0.14f;
                output_color = saturate((v * (a * v + b)) / (v * (c * v + d) + e));
                break;
            }
            // Reinhard-Jodie tonemapping
            case 5:
            {
                float l = v.r() * 0.2126f + v.g() * 0.7152f + v.b() * 0.0722f;
                Color tv = v / (v + 1.0f);
                Color a = v / (l + 1.0f);
                output_color = a + tv * (tv - a);
                break;
            }
            // Extended Reinhard tonemapping
            case 6:
            {
                Color numerator = v * ((v / Color(max_white * max_white)) + 1.0f);
                output_color = numerator / (v + 1.0f);
                break;
            }
            // Extended Reinhard Luminance tonemapping
            case 7:
            {
                float l_old = v.luminance();
                float numerator = l_old * (1.0f + (l_old / (max_white * max_white)));
                float l_new = numerator / (1.0f + l_old);
                output_color = change_luminance(v, l_new);
                break;
            }
            default:
                break;
            }

            return output_color;
        }
        void execute()
        {
            // set proper resolution and allocate memory to output image
            m_output->initialize(m_input->resolution());

            // float a = 2.51f, b = 0.03f, c = 2.43f, d = 0.59f, e = 0.14f;
            float max_white = -Infinity;

            for (auto pixel : m_input->bounds())
            {
                Color v = m_input->get(pixel);

                if (max_white > v.luminance())
                {
                    max_white = v.luminance();
                }
            }

            for (auto pixel : m_input->bounds())
            {
                Color v = m_input->get(pixel);
                // second arguement chooses the tonemapping method (1...7)
                m_output->get(pixel) = tonemap(v, max_white, choice);
            }

            // save output image
            m_output->save();
        }

        /// @brief An optional textual representation of this class, which can be useful for debugging.
        std::string toString() const override
        {
            return tfm::format(
                "Tonemapping[\n"
                "  m_input = %s,\n"
                "  m_output = %s,\n"
                "]",
                indent(m_input),
                indent(m_output));
        }
    };

} // namespace lightwave
REGISTER_POSTPROCESS(Tonemapping, "tonemapping")