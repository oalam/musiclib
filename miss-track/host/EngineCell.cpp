#include "host/EngineCell.h"

namespace misstrack::host
{

void EngineCell::publish (const Engine& engine) noexcept
{
    const auto s = engine.status();
    if (s.overviewGeneration != publishedGeneration)
    {
        peaks.publish (engine.overview());
        publishedGeneration = s.overviewGeneration;
    }
    state.publish (s);
}

} // namespace misstrack::host
