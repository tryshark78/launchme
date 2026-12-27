#pragma once
#include "game_music.hpp"

namespace game_music {
struct CleanupResult { size_t removed=0; bool failed=false; };

// The music directory also accepts user files. Only automatic downloads have
// a matching unpicked sidecar and are written by the resolver as .m4a.
inline CleanupResult clearAutomaticTracks(const std::filesystem::path& folder) {
    CleanupResult result;
    std::error_code ec;
    if (folder.empty() || !std::filesystem::exists(folder,ec)) return {0,bool(ec)};
    std::filesystem::directory_iterator it(folder,ec), end;
    for (; !ec && it!=end; it.increment(ec)) {
        const auto path=it->path();
        if (path.extension()!=L".track") continue;
        const auto stem=path.stem().wstring();
        std::string key;
        for (const auto ch:stem) if (ch<128) key+=static_cast<char>(ch);
        if (sanitizeCacheKey(key)!=stem) continue;
        const auto track=readTrack(folder,key);
        if (!track || track->picked || (track->source!="youtube" && track->source!="itunes")) continue;
        std::error_code error;
        if (std::filesystem::remove(folder/(stem+L".m4a"),error)) ++result.removed;
        if (!error) std::filesystem::remove(path,error);
        if (error) result.failed=true;
    }
    result.failed |= bool(ec);
    return result;
}
}
