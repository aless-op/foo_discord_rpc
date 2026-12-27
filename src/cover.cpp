#include <algorithm>
#include <atomic>
#include <cctype>
#include <mutex>
#include <set>
#include <stdexcept>
#include <vector>
#include <SDK/foobar2000.h>
#include <SDK/album_art.h>
#include <SDK/http_client.h>
#include <nlohmann/json.hpp>
#include "image_hash.h"
#include "cover.h"

namespace
{
    abort_callback_impl &abort_object()
    {
        static abort_callback_impl instance;
        return instance;
    }

    std::atomic<int> g_running{0};

    std::atomic<uint64_t> g_generation{0};
    bool is_stale(uint64_t g) { return g != 0 && g != g_generation.load(); }

    struct RunningGuard
    {
        RunningGuard() { g_running++; }
        ~RunningGuard() { g_running--; }
    };

    std::string url_encode(const char *text)
    {
        std::string result;
        for (const char *p = text; *p != '\0'; ++p)
        {
            unsigned char c = *p;
            if ((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '-' || c == '_' || c == '.' || c == '~')
            {
                result += c;
            }
            else if (c == ' ')
            {
                result += '+';
            }
            else
            {
                result += std::format("%{:02X}", c);
            }
        }
        return result;
    }

    pfc::string8 cache_dir()
    {
        return core_api::pathInProfile("foo_discord_rpc");
    }

    pfc::string8 cache_file()
    {
        return pfc::string8(cache_dir()) + "\\covers.json";
    }

    bool is_mbid(const std::string &text)
    {
        if (text.length() != 36)
            return false;
        if (text[8] != '-' || text[13] != '-' || text[18] != '-' || text[23] != '-')
            return false;
        for (size_t i = 0; i < text.length(); i++)
        {
            if (i == 8 || i == 13 || i == 18 || i == 23)
                continue;
            if (!std::isxdigit(static_cast<unsigned char>(text[i])))
                return false;
        }
        return true;
    }

    std::string normalize(const std::string &text)
    {
        std::string result;
        int depth = 0;
        std::string t = text;
        if (t.ends_with(" - Single"))
            t.resize(t.size() - 9);
        if (t.ends_with(" - EP"))
            t.resize(t.size() - 5);
        for (unsigned char c : t)
        {
            if (c == '(' || c == '[')
            {
                depth++;
                continue;
            }
            if (c == ')' || c == ']')
            {
                if (depth > 0)
                    depth--;
                continue;
            }
            if (depth > 0)
                continue;
            if (c >= 0x80)
                result += static_cast<char>(c);
            else if (std::isalnum(c))
                result += static_cast<char>(std::tolower(c));
        }
        return result;
    }

    std::string find_itunes_cover(const std::string &artist, const std::string &album, abort_callback &abort, uint64_t generation, bool has_embedded, uint64_t embedded)
    {
        std::string want_artist = normalize(artist);
        std::string want_album = normalize(album);
        if (want_artist.empty() || want_album.empty())
            return "";
        std::string term = artist + " " + album;
        bool non_ascii = false;
        for (unsigned char c : artist + album)
        {
            if (c >= 0x80)
                non_ascii = true;
        }
        const char *stores[] = {"", "&country=JP&lang=ja_jp"};
        for (const char *store : stores)
        {
            if (store[0] != '\0' && !non_ascii)
                continue;
            std::string url = "https://itunes.apple.com/search?term=" + url_encode(term.c_str()) + "&entity=album&limit=8" + store;
            auto data = nlohmann::json::parse(fetch(url, abort, 3, generation, "iTunes search"));
            int checked = 0;
            for (const auto &item : data.at("results"))
            {
                std::string art = item.value("artworkUrl100", "");
                size_t pos = art.find("100x100");
                if (pos == std::string::npos)
                    continue;
                bool accept = false;
                if (has_embedded)
                {
                    if (checked++ >= 5)
                        break;
                    uint64_t other = 0;
                    if (url_hash(art, abort, other, 3, generation))
                    {
                        int d = hash_distance(embedded, other);
                        FB2K_console_print("iTunes candidate distance: ", std::to_string(d).c_str());
                        accept = d <= hash_match_threshold;
                    }
                }
                else
                {
                    accept = normalize(item.value("artistName", "")) == want_artist && normalize(item.value("collectionName", "")) == want_album;
                }
                if (!accept)
                    continue;
                art.replace(pos, 7, "600x600");
                return art;
            }
        }
        return "";
    }

    std::mutex g_artist_mutex;
    std::unordered_map<std::string, std::string> g_artist_ids;

    std::string find_artist_id(const std::string &artist, abort_callback &abort, uint64_t generation)
    {
        std::string query = "alias:\"" + artist + "\" OR artist:\"" + artist + "\"";
        std::string url = "https://musicbrainz.org/ws/2/artist/?query=" + url_encode(query.c_str()) + "&fmt=json&limit=5";
        std::string body = fetch(url, abort, 5, generation, "artist lookup");
        auto data = nlohmann::json::parse(body);
        for (const auto &item : data.at("artists"))
        {
            if (item.value("score", 0) >= 90)
            {
                return item.value("id", "");
            }
        }
        return "";
    }

    bool cover_matches(const std::string &url, bool has_embedded, uint64_t embedded, abort_callback &abort, uint64_t generation)
    {
        std::string body = fetch(url, abort, 8, generation, "cover");
        if (!has_embedded)
            return true;
        uint64_t other = 0;
        if (!image_hash(body.data(), body.size(), other))
            return false;
        int d = hash_distance(embedded, other);
        FB2K_console_print("MusicBrainz cover distance: ", std::to_string(d).c_str());
        return d <= hash_match_threshold;
    }
}

void cover_shutdown()
{
    abort_object().set();
    ULONGLONG deadline = GetTickCount64() + 3000;
    while (g_running > 0 && GetTickCount64() < deadline)
    {
        Sleep(20);
    }
}

std::string fetch(const std::string &url, abort_callback &abort, int max_attempts, uint64_t generation, const char *label)
{
    abort.check();
    for (int attempt = 1;; attempt++)
    {
        try
        {
            if (is_stale(generation))
                throw std::runtime_error("stale");
            auto request = http_client::get()->create_request("GET");
            request->add_header("User-Agent", "foo_discord_rpc/0.1 (https://github.com/aless-op/foo_discord_rpc)");
            file::ptr reply = request->run(url.c_str(), abort);
            std::string result;
            char buffer[8192];
            for (;;)
            {
                size_t n = reply->read(buffer, sizeof(buffer), abort);
                if (n == 0)
                    break;
                result.append(buffer, n);
            }
            return result;
        }
        catch (const std::exception &e)
        {
            if (abort.is_aborting() || is_stale(generation) || attempt >= max_attempts || std::string(e.what()).find("404") != std::string::npos)
            {
                throw;
            }
            int wait = static_cast<int>((std::min)(2.0 * attempt, 10.0));
            FB2K_console_print(label, ": attempt ", std::to_string(attempt).c_str(), "/", std::to_string(max_attempts).c_str(), " failed (", e.what(), "), retrying in ", std::to_string(wait).c_str(), "s");
            abort.sleep(wait);
        }
    }
}

std::string find_cover(const char *mbid, const char *group_mbid, const char *artist, const char *album, bool &definitive, uint64_t generation, bool has_embedded, uint64_t embedded)
{
    RunningGuard guard;
    abort_callback_impl &g_abort = abort_object();
    auto cancelled = [&]
    { return g_abort.is_aborting() || is_stale(generation); };
    definitive = false;
    bool clean = true;
    std::vector<std::string> candidates;
    if (is_mbid(group_mbid))
    {
        candidates.push_back("https://coverartarchive.org/release-group/" + std::string(group_mbid) + "/front-500");
    }
    if (is_mbid(mbid))
    {
        candidates.push_back("https://coverartarchive.org/release/" + std::string(mbid) + "/front-500");
    }
    if (!candidates.empty())
    {
        for (const auto &candidate : candidates)
        {
            if (cancelled())
            {
                definitive = false;
                return "";
            }
            try
            {
                if (cover_matches(candidate, has_embedded, embedded, g_abort, generation))
                {
                    definitive = true;
                    return candidate;
                }
            }
            catch (const std::exception &e)
            {
                if (cancelled())
                {
                    definitive = false;
                    return "";
                }
                std::string message = e.what();
                if (message.find("404") == std::string::npos)
                {
                    FB2K_console_print("Release-group has no cover: ", e.what());
                    definitive = false;
                    return "";
                }
            }
        }
        if (!has_embedded)
        {
            definitive = true;
            return "";
        }
    }
    bool itunes_failed = false;
    if (!cancelled() && artist[0] != '\0' && album[0] != '\0')
    {
        try
        {
            std::string art = find_itunes_cover(artist, album, g_abort, generation, has_embedded, embedded);
            if (!art.empty() && art.size() <= 256)
            {
                definitive = true;
                return art;
            }
        }
        catch (const std::exception &e)
        {
            if (cancelled())
            {
                definitive = false;
                return "";
            }
            FB2K_console_print("iTunes lookup failed: ", e.what());
            itunes_failed = true;
        }
    }
    try
    {
        std::string known_id;
        {
            std::lock_guard<std::mutex> lock(g_artist_mutex);
            auto it = g_artist_ids.find(artist);
            if (it != g_artist_ids.end())
                known_id = it->second;
        }
        std::string query;
        if (known_id.empty())
        {
            query = "release:\"" + std::string(album) + "\" AND artist:\"" + std::string(artist) + "\"";
        }
        else
        {
            query = "release:\"" + std::string(album) + "\" AND arid:" + known_id;
        }

        std::string url = "https://musicbrainz.org/ws/2/release/?query=" + url_encode(query.c_str()) + "&fmt=json&limit=5";
        std::string body = fetch(url, g_abort, 5, generation, "release search");
        std::set<std::string> tried_groups;
        auto data = nlohmann::json::parse(body);
        if (data.at("releases").empty() && known_id.empty())
        {
            g_abort.sleep(1.0);
            std::string artist_id = find_artist_id(artist, g_abort, generation);
            if (!artist_id.empty())
            {
                {
                    std::lock_guard<std::mutex> lock(g_artist_mutex);
                    g_artist_ids[artist] = artist_id;
                }
                g_abort.sleep(1.0);
                std::string query2 = "release:\"" + std::string(album) + "\" AND arid:" + artist_id;
                std::string url2 = "https://musicbrainz.org/ws/2/release/?query=" + url_encode(query2.c_str()) + "&fmt=json&limit=5";
                data = nlohmann::json::parse(fetch(url2, g_abort, 5, generation, "release search"));
            }
        }
        for (const auto &item : data.at("releases"))
        {
            if (cancelled())
            {
                definitive = false;
                return "";
            }
            std::string id = item.value("id", "");
            std::string title = item.value("title", "");
            std::string date = item.value("date", "");
            if (item.contains("release-group"))
            {
                std::string group_id = item["release-group"].value("id", "");
                if (!group_id.empty() && tried_groups.insert(group_id).second)
                {
                    try
                    {
                        std::string coverUrl = "https://coverartarchive.org/release-group/" + group_id + "/front-500";
                        if (cover_matches(coverUrl, has_embedded, embedded, g_abort, generation))
                        {
                            definitive = true;
                            return coverUrl;
                        }
                    }
                    catch (const std::exception &e)
                    {
                        if (cancelled())
                        {
                            definitive = false;
                            return "";
                        }
                        std::string message = e.what();
                        if (message.find("404") == std::string::npos)
                        {
                            FB2K_console_print("Release-group cover request failed: ", e.what());
                            clean = false;
                            break;
                        }
                    }
                }
            }
            g_abort.sleep(1.0);
            try
            {
                std::string coverUrl = "https://coverartarchive.org/release/" + id + "/front-500";
                if (cover_matches(coverUrl, has_embedded, embedded, g_abort, generation))
                {
                    definitive = true;
                    return coverUrl;
                }
            }
            catch (const std::exception &e)
            {
                if (cancelled())
                {
                    definitive = false;
                    return "";
                }
                std::string message = e.what();
                if (message.find("404") == std::string::npos)
                {
                    FB2K_console_print("Cover request failed on release ", title.c_str(), ": ", e.what());
                    clean = false;
                    break;
                }
            }
        }
    }
    catch (const std::exception &e)
    {
        if (cancelled())
        {
            definitive = false;
            return "";
        }
        clean = false;
        FB2K_console_print("Cover request failed: ", e.what());
    }
    definitive = clean && !itunes_failed;
    return "";
}

uint64_t cover_new_generation()
{
    return ++g_generation;
}

void cover_cache_load(std::unordered_map<std::string, std::string> &out)
{
    abort_callback_impl &g_abort = abort_object();
    try
    {
        file::ptr f;
        if (!filesystem::g_exists(cache_file(), g_abort))
        {
            return;
        }
        filesystem::g_open_read(f, cache_file(), g_abort);
        pfc::string8 text;
        f->read_string_raw(text, g_abort);
        auto data = nlohmann::json::parse(text.c_str());
        for (auto &[key, value] : data.items())
        {
            if (value.is_string() && !value.get<std::string>().empty())
            {
                out[key] = value.get<std::string>();
            }
        }
    }
    catch (const std::exception &e)
    {
        FB2K_console_print("Covers cache file missing or corrupted: ", e.what());
    }
}

void cover_cache_save(const std::unordered_map<std::string, std::string> &cache)
{
    abort_callback_impl &g_abort = abort_object();
    try
    {
        if (!filesystem::g_exists(cache_dir(), g_abort))
        {
            filesystem::g_create_directory(cache_dir(), g_abort);
        }
        std::unordered_map<std::string, std::string> found;
        for (const auto &[key, value] : cache)
        {
            if (!value.empty())
                found[key] = value;
        }
        nlohmann::json j = found;
        std::string text = j.dump(2);
        file::ptr f;
        std::string tmp = std::string(cache_file().c_str()) + ".tmp";
        filesystem::g_open_write_new(f, tmp.c_str(), g_abort);
        f->write_object(text.data(), text.size(), g_abort);
        f.release();
        if (filesystem::g_exists(cache_file(), g_abort))
            filesystem::g_remove(cache_file(), g_abort);
        filesystem::g_move(tmp.c_str(), cache_file(), g_abort);
    }
    catch (const std::exception &e)
    {
        FB2K_console_print("Could not save covers cache: ", e.what());
    }
}
