#include "host/Mk2Thread.h"

#include "engine/Messages.h"

#include <catch2/catch_test_macros.hpp>

#include <algorithm>
#include <chrono>
#include <deque>
#include <mutex>
#include <thread>
#include <utility>
#include <vector>

// Le fil de la MK2 sur une fausse poignee HID : ce que l'hote recoit, ce que
// la MK2 recoit, a l'ouverture, au debranchement et a l'arret.

using misstrack::Status;
using misstrack::host::Mk2Source;
using misstrack::host::Mk2Target;
using misstrack::host::Mk2Thread;
namespace cc = misstrack::cc;

namespace
{
    using Report = std::vector<std::uint8_t>;
    using Control = std::pair<int, int>;

    /** La MK2 vue par le test, partagee avec le fil. */
    struct Bench
    {
        std::mutex mutex;
        std::deque<Report> reads;
        std::vector<Report> written;
        bool present = true;
        bool refuse = false; // debranchee : tout appel rend -1
        int opened = 0;

        void feed (Report r)
        {
            const std::lock_guard lock (mutex);
            reads.push_back (std::move (r));
        }

        void set (bool nowPresent, bool nowRefuse)
        {
            const std::lock_guard lock (mutex);
            present = nowPresent;
            refuse = nowRefuse;
        }

        std::vector<Report> writes()
        {
            const std::lock_guard lock (mutex);
            return written;
        }

        int count (std::uint8_t idMask, std::uint8_t id)
        {
            const std::lock_guard lock (mutex);
            return (int) std::count_if (written.begin(), written.end(),
                                        [=] (const Report& r) { return (r[0] & idMask) == id; });
        }
    };

    class FakeHandle final : public mk2::HidHandle
    {
    public:
        explicit FakeHandle (Bench& benchToUse) : bench (benchToUse) {}

        int write (std::span<const std::uint8_t> report) override
        {
            const std::lock_guard lock (bench.mutex);
            if (bench.refuse)
                return -1;
            bench.written.emplace_back (report.begin(), report.end());
            return (int) report.size();
        }

        int read (std::span<std::uint8_t> out, int) override
        {
            {
                const std::lock_guard lock (bench.mutex);
                if (bench.refuse)
                    return -1;
                if (! bench.reads.empty())
                {
                    const Report r = bench.reads.front();
                    bench.reads.pop_front();
                    std::copy (r.begin(), r.end(), out.begin());
                    return (int) r.size();
                }
            }
            std::this_thread::sleep_for (std::chrono::milliseconds (1));
            return 0;
        }

        int getInputReport (std::uint8_t, std::span<std::uint8_t>) override { return -1; }

    private:
        Bench& bench;
    };

    Mk2Source source (Bench& bench)
    {
        return { [&bench]
                 {
                     const std::lock_guard lock (bench.mutex);
                     return bench.present;
                 },
                 [&bench]
                 {
                     {
                         const std::lock_guard lock (bench.mutex);
                         ++bench.opened;
                     }
                     return mk2::Device (std::make_unique<FakeHandle> (bench));
                 } };
    }

    struct FakeTarget final : Mk2Target
    {
        mutable std::mutex mutex;
        std::vector<Control> controls;
        std::vector<bool> direct;

        void pushMk2 (int controller, int value) noexcept override
        {
            const std::lock_guard lock (mutex);
            controls.emplace_back (controller, value);
        }

        void setMk2Direct (bool d) noexcept override
        {
            const std::lock_guard lock (mutex);
            direct.push_back (d);
        }

        Status status() const noexcept override { return {}; }

        std::vector<Control> seen() const
        {
            const std::lock_guard lock (mutex);
            return controls;
        }

        std::vector<bool> directSeen() const
        {
            const std::lock_guard lock (mutex);
            return direct;
        }
    };

    constexpr Mk2Thread::Timing fast { 5, 1, 2.0 };

    template <typename Predicate>
    bool eventually (Predicate&& done)
    {
        for (int i = 0; i < 2000; ++i)
        {
            if (done())
                return true;
            std::this_thread::sleep_for (std::chrono::milliseconds (1));
        }
        return false;
    }

    Report buttons (mk2::Button held)
    {
        Report data ((std::size_t) mk2::buttonsReportLen, 0);
        data[0] = mk2::reportButtons;
        const auto bit = (std::size_t) held;
        data[1 + bit / 8] = (std::uint8_t) (1u << (bit % 8));
        return data;
    }

    Report noButtons()
    {
        Report data ((std::size_t) mk2::buttonsReportLen, 0);
        data[0] = mk2::reportButtons;
        return data;
    }

    bool isDisplay (const Report& r) { return (r[0] & 0xFE) == mk2::reportDisplay; }
}

TEST_CASE ("fil MK2 : a l'ouverture, les deux ecrans entiers et les LED partent", "[host][mk2thread]")
{
    Bench bench;
    FakeTarget target;
    Mk2Thread thread (target, source (bench), fast);

    REQUIRE (eventually ([&] { return thread.connected(); }));
    CHECK (bench.count (0xFE, mk2::reportDisplay) >= mk2::displayCount * mk2::chunkCount);
    CHECK (bench.count (0xFF, mk2::reportLedButtons) >= 1);
    CHECK (target.directSeen() == std::vector<bool> { true });
}

TEST_CASE ("fil MK2 : rien n'est reecrit tant que rien ne change", "[host][mk2thread]")
{
    Bench bench;
    FakeTarget target;
    Mk2Thread thread (target, source (bench), fast);

    REQUIRE (eventually ([&] { return thread.connected(); }));
    const auto before = bench.writes().size();
    std::this_thread::sleep_for (std::chrono::milliseconds (30)); // une quinzaine de rafraichissements
    CHECK (bench.writes().size() == before);
}

TEST_CASE ("fil MK2 : un bouton de la table devient une commande", "[host][mk2thread]")
{
    Bench bench;
    FakeTarget target;
    Mk2Thread thread (target, source (bench), fast);
    REQUIRE (eventually ([&] { return thread.connected(); }));

    bench.feed (buttons (mk2::Button::shift));
    bench.feed (noButtons());
    REQUIRE (eventually ([&] { return target.seen().size() == 2; }));
    CHECK (target.seen() == std::vector<Control> { { cc::shift, 127 }, { cc::shift, 0 } });
}

TEST_CASE ("fil MK2 : debranchee, ce qui etait tenu est relache, puis elle est reprise", "[host][mk2thread]")
{
    Bench bench;
    FakeTarget target;
    Mk2Thread thread (target, source (bench), fast);
    REQUIRE (eventually ([&] { return thread.connected(); }));

    bench.feed (buttons (mk2::Button::display3)); // un bouton de scene tenu
    REQUIRE (eventually ([&] { return target.seen().size() == 1; }));

    bench.set (false, true);
    REQUIRE (eventually ([&] { return ! thread.connected(); }));
    REQUIRE (eventually ([&] { return target.seen().size() == 2; }));
    CHECK (target.seen() == std::vector<Control> { { cc::sceneFirst + 2, 127 }, { cc::sceneFirst + 2, 0 } });
    CHECK (target.directSeen() == std::vector<bool> { true, false });

    bench.set (true, false);
    REQUIRE (eventually ([&] { return thread.connected(); }));
    CHECK (bench.opened == 2);
    CHECK (target.directSeen() == std::vector<bool> { true, false, true });
}

TEST_CASE ("fil MK2 : absente, elle n'est pas ouverte", "[host][mk2thread]")
{
    Bench bench;
    bench.present = false;
    FakeTarget target;
    {
        Mk2Thread thread (target, source (bench), fast);
        std::this_thread::sleep_for (std::chrono::milliseconds (30));
        CHECK_FALSE (thread.connected());
    }
    CHECK (bench.opened == 0);
    CHECK (target.directSeen().empty());
}

TEST_CASE ("fil MK2 : a l'arret, LED eteintes et ecrans noirs", "[host][mk2thread]")
{
    Bench bench;
    FakeTarget target;
    std::size_t before = 0;
    {
        Mk2Thread thread (target, source (bench), fast);
        REQUIRE (eventually ([&] { return thread.connected(); }));
        before = bench.writes().size();
    }

    const auto all = bench.writes();
    REQUIRE (all.size() > before);
    int displays = 0;
    bool black = true, dark = true;
    for (std::size_t i = before; i < all.size(); ++i)
    {
        const Report& r = all[i];
        if (isDisplay (r))
        {
            ++displays;
            black = black && std::all_of (r.begin() + mk2::chunkHeaderBytes, r.end(), [] (std::uint8_t b) { return b == 0; });
        }
        else
        {
            dark = dark && std::all_of (r.begin() + 1, r.end(), [] (std::uint8_t b) { return b == 0; });
        }
    }
    CHECK (displays == mk2::displayCount * mk2::chunkCount);
    CHECK (black);
    CHECK (dark);
}
