#pragma once

#include "mk2/Device.h"

namespace mk2
{

/** Nombre de MK2 visibles en HID (17CC:1140). */
int countDevices();

/** Ouvre la premiere MK2 par hidapi. Leve NotFoundError si aucune n'est
    visible, OpenError si elle refuse de s'ouvrir. Sur Linux, l'etat des
    boutons est demande par GET_REPORT (cf. Device). */
Device openDevice();

} // namespace mk2
