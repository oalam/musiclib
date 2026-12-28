#pragma once

// La fenetre en arriere-plan ou masquee, macOS met l'app en veille (App Nap) :
// son minuteur s'arrete plusieurs secondes, et les ecrans ne partent plus vers
// mr-brain (slice 21.D ; 13,7 s de silence mesurees le 2026-12-28, iTerm2 au
// premier plan). L'app est un instrument : elle demande a rester eveillee tant
// qu'elle tourne. Sans effet hors de macOS.
namespace misstables::app
{
    void stayAwake();
}
