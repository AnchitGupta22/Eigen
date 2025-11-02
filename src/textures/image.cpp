#include <lightwave.hpp>
#include <vector>

namespace lightwave
{

    class ImageTexture : public Texture
    {
        enum class BorderMode
        {
            Clamp,
            Repeat,
        };

        enum class FilterMode
        {
            Nearest,
            Bilinear,
        };

        ref<Image> m_image;
        float m_exposure;
        BorderMode m_border;
        FilterMode m_filter;
        int width;
        int height;
        // joint pdf p(x,y) of illuminance for every pixel, size = [width, height]
        std::vector<std::vector<float>> pdf;
        // marginal pdf p(y) of illuminance along y, size = [height]
        std::vector<float> marginal_pdf;
        // cibditional pdf p(x|y) of illuminance for every pixel, size = [width,height]
        std::vector<std::vector<float>> conditional_pdf;
        // comlutative distribution function along y size = [height]
        std::vector<float> cdf_y;
        // comlutative distribution function along x size = [height,width]
        std::vector<std::vector<float>> cdf_x;

    public:
        ImageTexture(const Properties &properties)
        {

            if (properties.has("filename"))
            {
                m_image = std::make_shared<Image>(properties);
            }
            else
            {
                m_image = properties.getChild<Image>();
            }
            m_exposure = properties.get<float>("exposure", 1);

            m_border =
                properties.getEnum<BorderMode>("border", BorderMode::Repeat,
                                               {
                                                   {"clamp", BorderMode::Clamp},
                                                   {"repeat", BorderMode::Repeat},
                                               });

            m_filter = properties.getEnum<FilterMode>(
                "filter", FilterMode::Bilinear,
                {
                    {"nearest", FilterMode::Nearest},
                    {"bilinear", FilterMode::Bilinear},
                });

            width = m_image->resolution().x();
            height = m_image->resolution().y();

            pdf.resize(width, std::vector<float>(height));
            marginal_pdf.resize(height);

            // compute joint pdf p(x,y) of illuminance for every pixel
            float sum_I = 0.f;
            // compute cumulative distribution function along y
            // pdf = {{0, 1, 2, 3}, {2, 3, 4, 5}, {4, 5, 6, 7}};
            // marginal_pdf = {6.0/42, 14.0 / 42, 22.0 / 42};
            // pdf = {{0, 1.0 / 42, 2.0 / 42, 3.0 / 42}, {2.0 / 42, 3.0 / 42, 4.0 / 42, 5.0 / 42}, {4.0 / 42, 5.0 / 42, 6.0 / 42, 7.0 / 42}};
            // marginal_pdf = {6.0 / 42, 14.0 / 42, 22.0 / 42};

            // width = 4;
            // height = 3;

            // Float vp = (Float)v / (Float)height;
            // Float sinTheta = std::sin(Pi * Float(v + .5f) / Float(height));
            // for (int u = 0; u < width; ++u)
            // {
            //     Float up = (Float)u / (Float)width;
            //     img[u + v * width] = Lmap->Lookup(Point2f(up, vp), filter).y();
            //     img[u + v * width] *= sinTheta;

            for (int i = 0; i < height; i++)
            {
                for (int j = 0; j < width; j++)
                {
                    // float sinTheta = std::sin(Pi * (1 - float(i) / float(height)));
                    // logger(EInfo, "sinTheta %f", sinTheta);
                    sum_I += (*m_image)(Point2i{j, i}).luminance();
                    marginal_pdf[i] += (*m_image)(Point2i{j, i}).luminance();
                }
            }

            for (int i = 0; i < height; i++)
            {
                for (int j = 0; j < width; j++)
                {
                    pdf[j][i] = float((*m_image)(Point2i{j, i}).luminance() / sum_I);
                }

                marginal_pdf[i] /= sum_I;
            }

            float sum_marginal_pdf = 0.f;
            cdf_y.resize(height);
            for (int i = 0; i < height; i++)
            {
                sum_marginal_pdf += marginal_pdf[i];
                cdf_y[i] = clamp(sum_marginal_pdf, 0.f, 1.f);
            }

            // compute cumulative distribution function along x
            cdf_x.resize(height, std::vector<float>(width));
            for (int i = 0; i < height; i++)
            {
                float sum = 0.f;
                for (int j = 0; j < width; j++)
                {

                    sum += pdf[j][i] / marginal_pdf[i];
                    cdf_x[i][j] = saturate(sum);
                }
            }

            // check cdf_x
            // for (int i = 0; i < height; i++)
            // {

            //     logger(EInfo, "cdf_x %f %f", cdf_x[i][0], cdf_x[i][width - 1]);
            // }
        }

        // handle border, given a point in lattice coord outside [0,res] and return the lattice coord in range [0,res]
        // reference code: PRBP
        Point2i handleBorder(const Point2i &lattice) const
        {
            // width
            const int resu = m_image->resolution().x();
            // height
            const int resv = m_image->resolution().y();
            Point2i fluv;
            if (lattice.x() >= 0 && lattice.x() < resu && lattice.y() >= 0 && lattice.y() < resv)
                return lattice;
            else
            {
                if (m_border == BorderMode::Clamp)
                {
                    fluv.x() = std::clamp(lattice.x(), 0,
                                          resu - 1);
                    fluv.y() = std::clamp(lattice.y(), 0,
                                          resv - 1);
                }
                else if (m_border == BorderMode::Repeat)
                {
                    // mod operation, same as PRBT
                    int result1 = lattice.x() - (lattice.x() / resu) * resu;
                    int result2 = lattice.y() - (lattice.y() / resv) * resv;

                    fluv.x() = (int)((result1 < 0) ? result1 + resu : result1);
                    fluv.y() = (int)((result2 < 0) ? result2 + resv : result2);
                }
            }

            return fluv;
        }

        Color evaluate(const Point2 &uv) const override
        {
            // NOTE: 1-uv.y(): shift the v to from [0,1] to [1,0],
            // which means the original of coord is defined in top left not bottom left
            const float u1 = uv.x();
            const float v1 = 1.0f - uv.y();

            // width
            const int resu = m_image->resolution().x();
            // height
            const int resv = m_image->resolution().y();

            // lattice coord, NOTE: (1-uv.y())
            Point2i fluv = {(int)floor(uv.x() * resu),
                            (int)floor((1.0f - uv.y()) * resv)};

            // handle border
            fluv = handleBorder(fluv);
            Color color = (*m_image)(fluv);

            if (m_filter == FilterMode::Bilinear)
            {
                // Compute discrete pixel coordinates and offsets
                const float u = u1 * resu - 0.5f;
                const float v = v1 * resv - 0.5f;
                const int flru = floor(u);
                const int flrv = floor(v);
                // weighted distance
                const float fu = u - flru;
                const float fv = v - flrv;

                Point2i neighbor0 = handleBorder({flru, flrv});
                Point2i neighbor1 = handleBorder({flru + 1, flrv});
                Point2i neighbor2 = handleBorder({flru, flrv + 1});
                Point2i neighbor3 = handleBorder({flru + 1, flrv + 1});

                Color color0 = (*m_image)(neighbor0);
                Color color1 = (*m_image)(neighbor1);
                Color color2 = (*m_image)(neighbor2);
                Color color3 = (*m_image)(neighbor3);

                color = ((1 - fu) * (1 - fv) * color0 + fu * (1 - fv) * color1 + (1 - fu) * fv * color2 +
                         fu * fv * color3);
            }
            else if (m_filter == FilterMode::Nearest)
            {
                fluv.x() = std::fmin(fluv.x(), resu - 1);
                fluv.y() = std::fmin(fluv.y(), resv - 1);
                color = (*m_image)(fluv);
            }

            return color *
                   m_exposure;
        }

        std::tuple<Point2, float> sample_2d(const Point2 &uv) const override
        {

            // find the bin which uv.y() lies  in in cdf_y to get sample.y()
            Point2 sample;

            const auto bin = std::upper_bound(cdf_y.begin(), cdf_y.end(), uv.y());
            const auto sample_y = bin - cdf_y.begin();
            sample.y() = sample_y + (uv.y() - *(bin - 1)) / (*(bin) - *(bin - 1));
            sample.y() = clamp(sample.y(), 0.f, height - 1.f);

            const auto &sampled_cdf_x = cdf_x[int(sample.y())];
            const auto bin_x = std::upper_bound(sampled_cdf_x.begin(), sampled_cdf_x.end(), uv.x());
            const auto sample_x = bin_x - sampled_cdf_x.begin();
            sample.x() = sample_x + (uv.x() - *(bin_x - 1)) / (*(bin_x) - *(bin_x - 1));
            sample.x() = clamp(sample.x(), 0.f, width - 1.f);

            // det|J| = 1 / (width * height)
            const float sampled_pdf = pdf[int(sample.x())][int(sample.y())] * width * height;

            // if (sampled_pdf == 0.f)
            // {
            //     logger(EInfo, "sample_pdf %f %f %f %f", int(sample.x()), int(sample.y()), (*m_image)(Point2i(sample.x(), sample.y())).luminance(), pdf[int(sample.x())][int(sample.y())]);
            // }

            // logger(EInfo, "sampled_pdf %f", sampled_pdf);
            // map to uv coord
            sample.x() = sample.x() / width;
            sample.y() = 1 - sample.y() / height;

            return {sample, sampled_pdf};
        }

        std::string toString() const override
        {
            return tfm::format("ImageTexture[\n"
                               "  image = %s,\n"
                               "  exposure = %f,\n"
                               "]",
                               indent(m_image), m_exposure);
        }
    };

} // namespace lightwave

REGISTER_TEXTURE(ImageTexture, "image")
