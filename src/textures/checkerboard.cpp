#include <lightwave.hpp>

namespace lightwave
{

    class CheckerboardTexture : public Texture
    {
        Vector2 scale;
        Color color0 = Color(0);
        Color color1 = Color(1);

    public:
        CheckerboardTexture(const Properties &properties)
        {
            scale = properties.get<Vector2>("scale");
            color0 = properties.get<Color>("color0");
            color1 = properties.get<Color>("color1");
        }

        Color evaluate(const Point2 &uv) const override
        {
            volatile float lu = floor(scale[0] * uv.x());
            volatile float lv = floor(scale[1] * uv.y());
            volatile int jump = ((int)lu + (int)lv) % 2;

            if (jump == 1)
                return color1;
            else
                return color0;
        }

        std::string toString() const override
        {
            return tfm::format("CheckerboardTexture[\n"
                               "  scale = %s\n"
                               "]",
                               scale);
        }
    };

} // namespace lightwave

REGISTER_TEXTURE(CheckerboardTexture, "checkerboard")
