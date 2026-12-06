#pragma once

#include <juce_events/juce_events.h>

#include <functional>
#include <optional>
#include <vector>

namespace mrsoundz
{

/** Une case de la bibliotheque (`GET /api/samples`) : un dossier final. */
struct Cell
{
    juce::String folder;
    int candidates = 0;
    int selected = 0;
    int toListen = 0;
};

/** Un candidat d'une case (`GET /api/samples/cell`). */
struct Entry
{
    juce::String source;   // relatif a Samples/
    juce::String name;
    juce::String status;   // pending, keep, drop
    juce::String note;     // vide si non mesuree
    double duration = 0.0;
    int bpm = 0;           // 0 : inconnu
    int stars = 0;
    bool selected = false;
};

struct ApiError
{
    enum class Kind { unreachable, http, malformed };
    Kind kind;
    juce::String message;
};

template <typename T>
struct ApiResult
{
    std::vector<T> items;
    std::optional<ApiError> error;

    bool ok() const noexcept { return ! error.has_value(); }
};

ApiResult<Cell> parseCells (const juce::String& json);
ApiResult<Entry> parseEntries (const juce::String& json);

/** Lecture seule de `scripts/api.py`. Les requetes partent sur un thread de
    travail, les reponses reviennent sur le thread message. */
class ApiClient final
{
public:
    /** `baseUrl` vide : `MR_SOUNDZ_API`, sinon `http://127.0.0.1:8765`. */
    explicit ApiClient (juce::String baseUrl = {});
    ~ApiClient();

    const juce::String& baseUrl() const noexcept { return base; }

    void fetchCells (std::function<void (ApiResult<Cell>)> done);
    void fetchEntries (const juce::String& folder, std::function<void (ApiResult<Entry>)> done);

private:
    struct Response
    {
        juce::String body;
        std::optional<ApiError> error;
    };

    Response get (const juce::URL&) const;

    template <typename T>
    void fetch (juce::URL url, ApiResult<T> (*parse) (const juce::String&), std::function<void (ApiResult<T>)> done);

    juce::String base;
    juce::ThreadPool pool { 1 };

    JUCE_DECLARE_WEAK_REFERENCEABLE (ApiClient)
    JUCE_DECLARE_NON_COPYABLE (ApiClient)
};

} // namespace mrsoundz
