#include <lightwave.hpp>
#ifdef LW_WITH_OIDN

#include <OpenImageDenoise/oidn.hpp>

namespace lightwave
{

    class Denoising final : public Postprocess
    {
    public:
        /// @brief The input noram image that is to be processed.
        ref<Image> m_normal;
        /// @brief The output albedo image that is to be processed.
        ref<Image> m_albedo;

        Denoising(const Properties &properties) : Postprocess(properties)
        {
            m_normal = properties.get<Image>("normals");
            m_albedo = properties.get<Image>("albedo");
        }

        void execute()
        {
            // set proper resolution and allocate memory to output image
            m_output->initialize(m_input->resolution());

            const int width = m_input->resolution().x();
            const int height = m_input->resolution().y();
            oidn::DeviceRef device = oidn::newDevice(oidn::DeviceType::CPU); // CPU
            device.commit();

            // Create a filter for denoising a beauty (color) image using optional auxiliary images too
            oidn::FilterRef filter = device.newFilter("RT");                                // generic ray tracing filter
            filter.setImage("color", m_input->data(), oidn::Format::Float3, width, height); // beauty
            if (m_normal)
                filter.setImage("normal", m_normal->data(), oidn::Format::Float3, width, height);
            if (m_albedo)
                filter.setImage("albedo", m_albedo->data(), oidn::Format::Float3, width, height);
            filter.setImage("output", m_output->data(), oidn::Format::Float3, width, height); // denoised beauty
            filter.set("hdr", true);                                                          // beauty image is HDR
            filter.set("cleanAux", true);
            filter.commit();

            // Filter the beauty image
            filter.execute();
            // Check for errors
            logger(EInfo, "denoise: %s", m_output->data());

            const char *errorMessage;
            if (device.getError(errorMessage) != oidn::Error::None)
                std::cout << "Error: " << errorMessage << std::endl;
            m_output->save();
        }

        /// @brief An optional textual representation of this class, which can be useful for debugging.
        std::string toString() const override
        {
            return tfm::format(
                "Denoising[\n"
                "  m_input = %s,\n"
                "  m_output = %s,\n"
                "]",
                indent(m_input),
                indent(m_output));
        }
    };

} // namespace lightwave
REGISTER_POSTPROCESS(Denoising, "denoising")
#endif
