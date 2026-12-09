#include "mk2/Hidapi.h"

#include <hidapi.h>

#include <string>

namespace mk2
{

namespace
{
    class HidapiHandle final : public HidHandle
    {
    public:
        explicit HidapiHandle (hid_device* deviceToUse) noexcept : device (deviceToUse) {}
        ~HidapiHandle() override { hid_close (device); }

        HidapiHandle (const HidapiHandle&) = delete;
        HidapiHandle& operator= (const HidapiHandle&) = delete;

        int write (std::span<const std::uint8_t> report) override
        {
            return hid_write (device, report.data(), report.size());
        }

        int read (std::span<std::uint8_t> out, int timeoutMs) override
        {
            return hid_read_timeout (device, out.data(), out.size(), timeoutMs);
        }

        int getInputReport (std::uint8_t id, std::span<std::uint8_t> out) override
        {
            if (out.empty())
                return -1;
            out[0] = id;
            return hid_get_input_report (device, out.data(), out.size());
        }

    private:
        hid_device* device;
    };

    std::string firstPath()
    {
        hid_init();
        std::string path;
        hid_device_info* const list = hid_enumerate (vendorId, productId);
        if (list != nullptr && list->path != nullptr)
            path = list->path;
        hid_free_enumeration (list);
        return path;
    }
}

int countDevices()
{
    hid_init();
    int n = 0;
    hid_device_info* const list = hid_enumerate (vendorId, productId);
    for (auto* info = list; info != nullptr; info = info->next)
        ++n;
    hid_free_enumeration (list);
    return n;
}

Device openDevice()
{
    const std::string path = firstPath();
    if (path.empty())
        throw NotFoundError ("aucune MK2 en HID (17cc:1140) : cable, alimentation ?");

    hid_device* const device = hid_open_path (path.c_str());
    if (device == nullptr)
        throw OpenError ("MK2 visible mais impossible a ouvrir : NIHardwareAgent la tient "
                         "peut-etre, ou macOS refuse l'acces (Surveillance de l'entree)");

#if defined(__linux__)
    const bool pollButtons = true;
#else
    const bool pollButtons = false;
#endif
    return Device (std::make_unique<HidapiHandle> (device), pollButtons);
}

} // namespace mk2
