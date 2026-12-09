#include "mk2/Device.h"

#include <algorithm>
#include <string>

namespace mk2
{

Device::Device (std::unique_ptr<HidHandle> handleToUse, bool pollButtonsToUse) noexcept
    : handle (std::move (handleToUse)), pollButtons (pollButtonsToUse)
{
}

std::span<const std::uint8_t> Device::read (int timeoutMs)
{
    if (pending)
    {
        pending = false;
        return lastButtons;
    }

    const int n = handle->read (buffer, timeoutMs);
    if (n < 0)
        throw Error ("lecture HID refusee : MK2 debranchee ?");
    const std::span<const std::uint8_t> report (buffer.data(), (std::size_t) n);

    if (! pollButtons || ! poll())
        return report;
    if (report.empty())
        return lastButtons;
    pending = true;
    return report;
}

/** Etat 0x01 demande a la MK2 ; vrai seulement s'il a change. */
bool Device::poll()
{
    std::array<std::uint8_t, buttonsReportLen> state {};
    const int n = handle->getInputReport (reportButtons, state);
    if (n < 0)
        throw Error ("lecture de l'etat des boutons refusee (GET_REPORT 0x01)");
    if (n < buttonsReportLen || (buttonsKnown && state == lastButtons))
        return false;
    lastButtons = state;
    buttonsKnown = true;
    return true;
}

void Device::write (std::span<const std::uint8_t> report)
{
    if (report.empty())
        return;
    if (handle->write (report) < 0)
        throw Error ("ecriture HID refusee (rapport " + std::to_string ((int) report[0]) + ", "
                     + std::to_string (report.size()) + " octets)");
}

void Device::send (const LedState& leds)
{
    const auto reports = leds.reports();
    write (reports.pads);
    write (reports.groups);
    write (reports.buttons);
}

void Device::sendFrame (int display, std::span<const std::uint8_t> frame)
{
    for (const auto& report : frameReports (display, frame))
        write (report);
}

} // namespace mk2
