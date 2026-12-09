#pragma once

#include "host/Mk2Thread.h"
#include "mk2/Hidapi.h"

namespace mrtrackz::host
{

/** La MK2 par hidapi, pour les hotes. En-tete seul : qui l'inclut se lie a
    `mr-trackz-mk2-hid`, la bibliotheque `host` reste sans hidapi. */
inline Mk2Source hidapiSource()
{
    return { [] { return ::mk2::countDevices() > 0; }, [] { return ::mk2::openDevice(); } };
}

} // namespace mrtrackz::host
