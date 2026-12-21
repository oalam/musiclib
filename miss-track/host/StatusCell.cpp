#include "host/StatusCell.h"

namespace misstrack::host
{

void StatusCell::publish (const Engine& engine) noexcept
{
    const auto s = engine.status();
    bpm.store (s.bpm);
    clockRunning.store (s.clockRunning);
    countedFromStart.store (s.countedFromStart);
    lengthBars.store (s.lengthBars);
    loop.store (s.loop);
    loopBars.store (s.loopBars);
    recapturePending.store (s.recapturePending);
    fader.store (s.fader);
    loopBpm.store (s.loopBpm);
    loopPhase.store (s.loopPhase);
    barsSinceFade.store (s.barsSinceFade);
    program.store (s.program);
    for (std::size_t i = 0; i < params.size(); ++i)
        params[i].store (s.params[i]);
    heldSide.store (s.heldSide);
    heldStart.store (s.heldStart);
    pickCase.store (s.pickCase);
    pickParam.store (s.pickParam);
    loopPeak.store (s.loopPeak);
    outPeak.store (s.outPeak);
    clips.store (s.clips);
    tick.store (s.tick);
    motionTick.store (s.motionTick);
    dropHoles.store (s.dropHoles);
    duckGain.store (s.duckGain);
    noisePos.store (s.noisePos);
    chorPhase.store (s.chorPhase);
    scatFlip.store (s.scatFlip);
    std::uint64_t sources = 0; // un seul atomique : le motif se relit entier
    for (std::size_t i = 0; i < s.scatSource.size(); ++i)
        sources |= (std::uint64_t) (s.scatSource[i] & 15u) << (4 * i);
    scatSource.store (sources);
    for (std::size_t i = 0; i < cases.size(); ++i)
        cases[i].store (s.cases[i]);
    sceneMask.store (s.sceneMask);
    bank.store (s.bank);
    for (std::size_t side = 0; side < 2; ++side)
    {
        scene[side].store (s.scene[side]);
        lockMask[side].store (s.lockMask[side]);
        for (std::size_t i = 0; i < locks[side].size(); ++i)
            locks[side][i].store (s.locks[side][i]);
    }
    menuPage.store ((int) s.menu.page);
    menuCursor.store (s.menu.cursor);
    menuProject.store (s.menu.project);
    menuEditing.store (s.menu.editing);
    menuConfirming.store (s.menu.confirming);
    for (std::size_t i = 0; i < menuValues.size(); ++i)
        menuValues[i].store (s.menu.values[i]);
    if (s.overviewGeneration != overviewGeneration.load())
    {
        const auto& source = engine.overview();
        for (std::size_t i = 0; i < source.size(); ++i)
            peaks[i].store (source[i]);
        overviewGeneration.store (s.overviewGeneration);
    }
}

void StatusCell::overview (Overview& out) const noexcept
{
    for (std::size_t i = 0; i < out.size(); ++i)
        out[i] = peaks[i].load();
}

Status StatusCell::status() const noexcept
{
    Status s;
    s.bpm = bpm.load();
    s.clockRunning = clockRunning.load();
    s.countedFromStart = countedFromStart.load();
    s.lengthBars = lengthBars.load();
    s.loop = loop.load();
    s.loopBars = loopBars.load();
    s.recapturePending = recapturePending.load();
    s.fader = fader.load();
    s.loopBpm = loopBpm.load();
    s.loopPhase = loopPhase.load();
    s.overviewGeneration = overviewGeneration.load();
    s.barsSinceFade = barsSinceFade.load();
    s.program = program.load();
    for (std::size_t i = 0; i < params.size(); ++i)
        s.params[i] = params[i].load();
    s.heldSide = heldSide.load();
    s.heldStart = heldStart.load();
    s.pickCase = pickCase.load();
    s.pickParam = pickParam.load();
    s.loopPeak = loopPeak.load();
    s.outPeak = outPeak.load();
    s.clips = clips.load();
    s.tick = tick.load();
    s.motionTick = motionTick.load();
    s.dropHoles = (std::uint16_t) dropHoles.load();
    s.duckGain = duckGain.load();
    s.noisePos = noisePos.load();
    s.chorPhase = chorPhase.load();
    s.scatFlip = (std::uint16_t) scatFlip.load();
    const std::uint64_t sources = scatSource.load();
    for (std::size_t i = 0; i < s.scatSource.size(); ++i)
        s.scatSource[i] = (std::uint8_t) (sources >> (4 * i) & 15u);
    for (std::size_t i = 0; i < cases.size(); ++i)
        s.cases[i] = (std::int8_t) cases[i].load();
    s.sceneMask = sceneMask.load();
    s.bank = bank.load();
    for (std::size_t side = 0; side < 2; ++side)
    {
        s.scene[side] = scene[side].load();
        s.lockMask[side] = lockMask[side].load();
        for (std::size_t i = 0; i < locks[side].size(); ++i)
            s.locks[side][i] = locks[side][i].load();
    }
    s.menu.page = (menu::Page) menuPage.load();
    s.menu.cursor = menuCursor.load();
    s.menu.project = menuProject.load();
    s.menu.editing = menuEditing.load();
    s.menu.confirming = menuConfirming.load();
    for (std::size_t i = 0; i < menuValues.size(); ++i)
        s.menu.values[i] = menuValues[i].load();
    return s;
}

} // namespace misstrack::host
