#ifndef WEB_LEADERBOARD_H
#define WEB_LEADERBOARD_H

#include <map>
#include <string>

#ifdef PLATFORM_WEB
#include <emscripten.h>
#endif

// Bridge between the C++ high-score tables and the web leaderboard backend
// (localStorage test mode or Firebase Firestore, see web/arcade-auth.js).
// On desktop these helpers are no-ops so the native build is unchanged.
namespace web_lb
{
    inline void Refresh(const std::string &gameKey)
    {
#ifdef PLATFORM_WEB
        EM_ASM({
            if (window.arcadeLeaderboard && typeof window.arcadeLeaderboard.refresh === "function")
                window.arcadeLeaderboard.refresh(UTF8ToString($0));
        }, gameKey.c_str());
#else
        (void)gameKey;
#endif
    }

    inline void Submit(const std::string &gameKey, int score, int level,
                       const std::string &displayName)
    {
#ifdef PLATFORM_WEB
        EM_ASM({
            if (window.arcadeLeaderboard && typeof window.arcadeLeaderboard.submitScore === "function") {
                try {
                    var result = window.arcadeLeaderboard.submitScore(
                        UTF8ToString($0), $1, $2, UTF8ToString($3));
                    if (result && typeof result.catch === "function")
                        result.catch(function () {});
                } catch (err) {}
            }
        }, gameKey.c_str(), score, level, displayName.c_str());
#else
        (void)gameKey;
        (void)score;
        (void)level;
        (void)displayName;
#endif
    }

    // Merge the cached server entries into the in-memory board without ever
    // lowering an existing score. One best score is kept per display name.
    inline void Merge(const std::string &gameKey, std::map<std::string, int> &board,
                      int maxEntries = 50)
    {
#ifdef PLATFORM_WEB
        int count = EM_ASM_INT({
            if (!window.arcadeLeaderboard || typeof window.arcadeLeaderboard.getCached !== "function")
                return 0;
            var entries = window.arcadeLeaderboard.getCached(UTF8ToString($0));
            return entries ? entries.length : 0;
        }, gameKey.c_str());

        char nameBuf[128];
        for (int i = 0; i < count && i < maxEntries; i++)
        {
            nameBuf[0] = '\0';
            int score = EM_ASM_INT({
                if (!window.arcadeLeaderboard || typeof window.arcadeLeaderboard.getCached !== "function")
                    return -1;
                var entries = window.arcadeLeaderboard.getCached(UTF8ToString($0));
                var entry = entries && entries[$1];
                if (!entry)
                    return -1;
                var name = String(entry.username || "");
                var ptr = $2;
                var maxChars = $3 - 1;
                var len = Math.min(name.length, maxChars);
                for (var j = 0; j < len; j++)
                    HEAPU8[ptr + j] = name.charCodeAt(j) & 0xff;
                HEAPU8[ptr + len] = 0;
                return (entry.score | 0);
            }, gameKey.c_str(), i, nameBuf, (int)sizeof(nameBuf));

            if (score < 0 || nameBuf[0] == '\0')
                continue;

            auto it = board.find(nameBuf);
            if (it == board.end() || score > it->second)
                board[nameBuf] = score;
        }
#else
        (void)gameKey;
        (void)board;
        (void)maxEntries;
#endif
    }

    inline void RefreshAndMerge(const std::string &gameKey, std::map<std::string, int> &board)
    {
        Refresh(gameKey);
        Merge(gameKey, board);
    }
}

#endif
