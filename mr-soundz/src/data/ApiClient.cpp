#include "data/ApiClient.h"

namespace mrsoundz
{

namespace
{
    template <typename T, typename Fn>
    ApiResult<T> parseArray (const juce::String& json, Fn&& readItem)
    {
        ApiResult<T> result;
        juce::var parsed;
        const auto status = juce::JSON::parse (json, parsed);
        const auto* array = parsed.getArray();

        if (status.failed() || array == nullptr)
        {
            result.error = ApiError { ApiError::Kind::malformed,
                                      status.failed() ? status.getErrorMessage() : juce::String ("liste attendue") };
            return result;
        }

        for (const auto& item : *array)
        {
            if (item.getDynamicObject() == nullptr)
            {
                result.items.clear();
                result.error = ApiError { ApiError::Kind::malformed, "objet attendu dans la liste" };
                return result;
            }
            result.items.push_back (readItem (item));
        }
        return result;
    }

    juce::String text (const juce::var& item, const char* key)
    {
        const auto& value = item[key];
        return value.isString() ? value.toString() : juce::String();
    }

    int integer (const juce::var& item, const char* key)
    {
        const auto& value = item[key];
        return value.isInt() || value.isInt64() || value.isDouble() ? (int) value : 0;
    }
}

ApiResult<Cell> parseCells (const juce::String& json)
{
    return parseArray<Cell> (json, [] (const juce::var& item)
    {
        Cell cell;
        cell.folder = text (item, "folder");
        cell.candidates = integer (item, "candidates");
        cell.selected = integer (item, "selected");
        cell.toListen = integer (item, "to_listen");
        return cell;
    });
}

ApiResult<Entry> parseEntries (const juce::String& json)
{
    return parseArray<Entry> (json, [] (const juce::var& item)
    {
        Entry entry;
        entry.source = text (item, "source");
        entry.name = text (item, "name");
        entry.status = text (item, "status");
        entry.note = text (item, "note");
        const auto& duration = item["duration"];
        entry.duration = duration.isDouble() || duration.isInt() ? (double) duration : 0.0;
        entry.bpm = integer (item, "bpm");
        entry.stars = integer (item, "stars");
        entry.selected = (bool) item["selected"];
        return entry;
    });
}

ApiClient::ApiClient (juce::String baseUrl)
    : base (baseUrl.isNotEmpty() ? baseUrl
                                 : juce::SystemStats::getEnvironmentVariable ("MR_SOUNDZ_API", "http://127.0.0.1:8765"))
{
}

ApiClient::~ApiClient()
{
    pool.removeAllJobs (true, 5000);
}

ApiClient::Response ApiClient::get (const juce::URL& url) const
{
    int status = 0;
    const auto stream = url.createInputStream (juce::URL::InputStreamOptions (juce::URL::ParameterHandling::inAddress)
                                                   .withConnectionTimeoutMs (2000)
                                                   .withStatusCode (&status));
    if (stream == nullptr)
        return { {}, ApiError { ApiError::Kind::unreachable, "API injoignable : " + base } };

    auto body = stream->readEntireStreamAsString();
    if (status != 200)
        return { {}, ApiError { ApiError::Kind::http, "HTTP " + juce::String (status) + " : " + body.substring (0, 200) } };

    return { std::move (body), std::nullopt };
}

template <typename T>
void ApiClient::fetch (juce::URL url, ApiResult<T> (*parse) (const juce::String&),
                       std::function<void (ApiResult<T>)> done)
{
    pool.addJob ([this, target = std::move (url), parse, callback = std::move (done)]
    {
        auto response = get (target);
        ApiResult<T> result;
        if (response.error.has_value())
            result.error = std::move (response.error);
        else
            result = parse (response.body);

        juce::MessageManager::callAsync ([weak = juce::WeakReference<ApiClient> (this), callback, delivered = std::move (result)]
        {
            if (weak != nullptr)
                callback (delivered);
        });
    });
}

void ApiClient::fetchCells (std::function<void (ApiResult<Cell>)> done)
{
    fetch<Cell> (juce::URL (base + "/api/samples"), &parseCells, std::move (done));
}

void ApiClient::fetchEntries (const juce::String& folder, std::function<void (ApiResult<Entry>)> done)
{
    fetch<Entry> (juce::URL (base + "/api/samples/cell").withParameter ("folder", folder),
                  &parseEntries, std::move (done));
}

} // namespace mrsoundz
