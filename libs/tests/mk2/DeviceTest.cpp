#include "mk2/Device.h"

#include <catch2/catch_test_macros.hpp>

#include <algorithm>
#include <deque>
#include <vector>

// Memes cas que les tests de Mk2Device de mr-brain/tests/test_hid_mk2.py.

namespace
{
    using Report = std::vector<std::uint8_t>;

    /** Ce que le faux a vu passer, garde par le test. */
    struct Log
    {
        std::deque<Report> reads;   // file de rapports d'interruption
        Report state;               // etat 0x01 interrogeable
        std::vector<Report> written;
        int polls = 0;
        bool refuse = false;        // tout appel rend -1
    };

    class FakeHandle final : public mk2::HidHandle
    {
    public:
        explicit FakeHandle (Log& logToUse) : log (logToUse) {}

        int write (std::span<const std::uint8_t> report) override
        {
            if (log.refuse)
                return -1;
            log.written.emplace_back (report.begin(), report.end());
            return (int) report.size();
        }

        int read (std::span<std::uint8_t> out, int) override
        {
            if (log.refuse)
                return -1;
            if (log.reads.empty())
                return 0;
            const Report r = log.reads.front();
            log.reads.pop_front();
            std::copy (r.begin(), r.end(), out.begin());
            return (int) r.size();
        }

        int getInputReport (std::uint8_t, std::span<std::uint8_t> out) override
        {
            if (log.refuse)
                return -1;
            ++log.polls;
            const auto n = std::min (out.size(), log.state.size());
            std::copy_n (log.state.begin(), n, out.begin());
            return (int) n;
        }

    private:
        Log& log;
    };

    Report state (std::uint8_t firstButtonByte = 0)
    {
        Report r ((std::size_t) mk2::buttonsReportLen, 0);
        r[0] = mk2::reportButtons;
        r[1] = firstButtonByte;
        return r;
    }

    Report padsReport()
    {
        Report r ((std::size_t) mk2::padsReportLen, 0);
        r[0] = mk2::reportPads;
        return r;
    }

    Report read (mk2::Device& dev)
    {
        const auto r = dev.read();
        return { r.begin(), r.end() };
    }

    mk2::Device device (Log& log, bool poll = false)
    {
        return mk2::Device (std::make_unique<FakeHandle> (log), poll);
    }
}

TEST_CASE ("sans interrogation : l'etat des boutons n'est jamais demande", "[mk2][device]")
{
    Log log { { padsReport() }, state() };
    auto dev = device (log);
    CHECK (read (dev) == padsReport());
    CHECK (read (dev).empty());
    CHECK (log.polls == 0);
}

TEST_CASE ("interrogation : l'etat ne sort que s'il a change", "[mk2][device]")
{
    Log log { {}, state() };
    auto dev = device (log, true);
    CHECK (read (dev) == state()); // premier etat : reference du decodeur
    CHECK (read (dev).empty());
    log.state = state (0x01);
    CHECK (read (dev) == state (0x01));
    CHECK (read (dev).empty());
}

TEST_CASE ("interrogation : le rapport des pads sort d'abord, l'etat attend son tour", "[mk2][device]")
{
    Log log { { padsReport() }, state (0x02) };
    auto dev = device (log, true);
    CHECK (read (dev) == padsReport());
    CHECK (read (dev) == state (0x02));
    CHECK (log.polls == 1); // le rapport en attente sort sans nouvelle interrogation
}

TEST_CASE ("interrogation : etat trop court ignore", "[mk2][device]")
{
    Log log { {}, { 0x01, 0x00 } };
    auto dev = device (log, true);
    CHECK (read (dev).empty());
}

TEST_CASE ("LED : trois rapports ecrits, dans l'ordre 0x80, 0x81, 0x82", "[mk2][device]")
{
    Log log;
    auto dev = device (log);
    mk2::LedState leds;
    leds.pads[0] = { 1, 2, 3 };
    dev.send (leds);
    REQUIRE (log.written.size() == 3);
    CHECK (log.written[0].size() == 1 + mk2::ledPadsLen);
    CHECK (log.written[0][0] == 0x80);
    CHECK (log.written[0][2] == 2);
    CHECK (log.written[1][0] == 0x81);
    CHECK (log.written[2][0] == 0x82);
}

TEST_CASE ("image : 8 rapports de 265 octets, de haut en bas", "[mk2][device]")
{
    Log log;
    auto dev = device (log);
    const Report frame ((std::size_t) mk2::frameBytes, 0xAA);
    dev.sendFrame (1, frame);
    REQUIRE (log.written.size() == 8);
    for (std::size_t i = 0; i < 8; ++i)
    {
        CHECK (log.written[i].size() == (std::size_t) mk2::chunkReportBytes);
        CHECK (log.written[i][0] == 0xE1);
        CHECK (log.written[i][3] == 8 * i);
        CHECK (log.written[i].back() == 0xAA);
    }
    CHECK_THROWS_AS (dev.sendFrame (2, frame), mk2::DisplayError);
}

TEST_CASE ("lecture, ecriture ou interrogation refusee : Error", "[mk2][device]")
{
    Log log;
    log.refuse = true;
    auto dev = device (log);
    CHECK_THROWS_AS (dev.read(), mk2::Error);
    CHECK_THROWS_AS (dev.send (mk2::LedState {}), mk2::Error);

    Log polled { {}, state() };
    auto dev2 = device (polled, true);
    CHECK (read (dev2) == state());
    polled.refuse = true;
    CHECK_THROWS_AS (dev2.read(), mk2::Error);
}
