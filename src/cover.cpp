#include <algorithm>
#include <set>
#include <cctype>
#include <vector>
#include <atomic>
#include <stdexcept>
#include <SDK/foobar2000.h>
#include <SDK/album_art.h>
#include <SDK/http_client.h>
#include <nlohmann/json.hpp>
#include "cover.h"

namespace {
    abort_callback_impl& abort_object() {
        static abort_callback_impl instance;
        return instance;
    }

    std::atomic<int> g_running{0};

    std::atomic<uint64_t> g_generation{0};
    bool is_stale(uint64_t g) { return g != 0 && g != g_generation.load(); }

    struct RunningGuard {
        RunningGuard() { g_running++; }
        ~RunningGuard() { g_running--; }
    };

    std::string url_encode(const char* text){
        std::string result;
        for (const char* p = text; *p != '\0'; ++p) {
            unsigned char c = *p;
            if ((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '-' || c == '_' || c == '.' || c == '~') {
                result += c;
            } else if (c == ' ') {
                result += '+';
            } else {
                result += std::format("%{:02X}", c);
            }
        }
        return result;
    }

    pfc::string8 cache_dir() {
        return core_api::pathInProfile("foo_discord_rpc");
    }

    pfc::string8 cache_file() {
        return pfc::string8(cache_dir()) + "\\covers.json";
    }

    bool is_mbid(const std::string& text) {
        if (text.length() != 36) return false;
        if (text[8] != '-' || text[13] != '-' || text[18] != '-' || text[23] != '-') return false;
        for (size_t i = 0; i < text.length(); i++) {
            if (i == 8 || i == 13 || i == 18 || i == 23) continue;
            if (!std::isxdigit(static_cast<unsigned char>(text[i]))) return false;
        }
        return true;
    }

    std::string fetch(const std::string& url, abort_callback& abort, int max_attempts = 5, uint64_t generation = 0) {
        abort.check();
        for (int attempt = 1; ; attempt++) {
            try {
                if (is_stale(generation)) throw std::runtime_error("stale");
                auto request = http_client::get()->create_request("GET");
                request->add_header("User-Agent", "foo_discord_rpc/0.1 (https://github.com/aless-op/foo_discord_rpc)");
                file::ptr reply = request->run(url.c_str(), abort);
                pfc::string8 text;
                reply->read_string_raw(text, abort);
                return std::string(text.c_str());
            } catch (const std::exception& e) {
                if (abort.is_aborting() || is_stale(generation)) {
                    FB2K_console_print("Lookup stopped: ", abort.is_aborting() ? "aborted" : "stale");
                    throw;
                }
                if (attempt >= max_attempts || std::string(e.what()).find("404") != std::string::npos) {
                    throw;
                }
                FB2K_console_print("Request failed, retrying (", e.what(), "): ", url.c_str());
                abort.sleep((std::min)(2.0 * attempt, 10.0));
            }
        }
    }
}

void cover_shutdown() {
    abort_object().set();
    ULONGLONG deadline = GetTickCount64() + 3000;
    while (g_running > 0 && GetTickCount64() < deadline) {
        Sleep(20);
    }
}

std::string find_cover(const char* mbid, const char* group_mbid, const char* artist, const char* album, bool& definitive, uint64_t generation) {
    RunningGuard guard;
    abort_callback_impl& g_abort = abort_object();
    auto cancelled = [&] { return g_abort.is_aborting() || is_stale(generation); };
    definitive = false;
    bool clean = true;
    std::vector<std::string> candidates;
    if (is_mbid(group_mbid)) {
        candidates.push_back("https://coverartarchive.org/release-group/" + std::string(group_mbid) + "/front-500");
    }
    if (is_mbid(mbid)) {
        candidates.push_back("https://coverartarchive.org/release/" + std::string(mbid) + "/front-500");
    }
    if (!candidates.empty()) {
        for (const auto& candidate : candidates) {
            if (cancelled()) { definitive = false; return ""; }
            try {
                fetch(candidate, g_abort, 8, generation);
                definitive = true;
                return candidate;
            } catch (const std::exception& e) {
                if (cancelled()) { definitive = false; return ""; }
                std::string message = e.what();
                if (message.find("404") == std::string::npos) {
                    FB2K_console_print("Release-group has no cover: ", e.what());
                    definitive = false;
                    return "";
                }
            }
        }
        definitive = true;
        return "";
    }
    try {
        std::string query = "release:\"" + std::string(album) + "\" AND artist:\"" + std::string(artist) + "\"";
        std::string url = "https://musicbrainz.org/ws/2/release/?query=" + url_encode(query.c_str()) + "&fmt=json&limit=5";
        std::string body = fetch(url, g_abort, 5, generation);
        std::set<std::string> tried_groups;
        auto data = nlohmann::json::parse(body);
        for (const auto& item : data.at("releases")) {
            if (cancelled()) { definitive = false; return ""; }
            std::string id = item.value("id", "");
            std::string title = item.value("title", "");
            std::string date = item.value("date", "");
            if (item.contains("release-group")) {
                std::string group_id = item["release-group"].value("id", "");

                if (!group_id.empty() && tried_groups.insert(group_id).second) {
                    try {
                        std::string coverUrl = "https://coverartarchive.org/release-group/" + group_id + "/front-500";

                        fetch(coverUrl, g_abort, 8, generation);

                        FB2K_console_print("Release-group cover retrieved: ", title.c_str());

                        definitive = true;
                        return coverUrl;

                    } catch (const std::exception& e) {
                        if (cancelled()) { definitive = false; return ""; }
                        std::string message = e.what();

                        if (message.find("404") == std::string::npos) {
                            FB2K_console_print("Release-group cover request failed: ", e.what());
                            clean = false;
                            break;
                        }
                    }
                }
            }
            FB2K_console_print("Candidate: ", title.c_str(), " | ", date.c_str(), " | ", id.c_str());
            g_abort.sleep(1.0);
            try {
                std::string coverUrl = "https://coverartarchive.org/release/" + id + "/front-500";
                fetch(coverUrl, g_abort, 8, generation);
                FB2K_console_print("Cover retrieved for: ", title.c_str());
                definitive = true;
                return coverUrl;
            } catch (const std::exception& e) {
                if (cancelled()) { definitive = false; return ""; }
                std::string message = e.what();
                if (message.find("404") == std::string::npos) {
                    FB2K_console_print("Cover request failed on release ", title.c_str(), ": ", e.what());
                    clean = false;
                    break;
                }
            }   
        }
    } catch (const std::exception& e) {
        if (cancelled()) { definitive = false; return ""; }
        clean = false;
        FB2K_console_print("Cover request failed: ", e.what());
    }
    definitive = clean;
    return "";
}

uint64_t cover_new_generation() {
    return ++g_generation;
}

void cover_cache_load(std::unordered_map<std::string, std::string>& out) {
    abort_callback_impl& g_abort = abort_object();
    try{
        file::ptr f;
        if (!filesystem::g_exists(cache_file(), g_abort)) {
            return;
        }
        filesystem::g_open_read(f, cache_file(), g_abort);
        pfc::string8 text;
        f->read_string_raw(text, g_abort);
        auto data = nlohmann::json::parse(text.c_str());
        for (auto& [key, value] : data.items()) {
            if (value.is_string() && !value.get<std::string>().empty()) {
                out[key] = value.get<std::string>();
            }
        }
    } catch(const std::exception& e) {
        //TODO: Prevent the file from being completely overwritten after this error
        FB2K_console_print("Covers cache file missing or corrupted: ", e.what());
    }
}

void cover_cache_save(const std::unordered_map<std::string, std::string>& cache) {
    abort_callback_impl& g_abort = abort_object();
    try {
        if (!filesystem::g_exists(cache_dir(), g_abort)) {
            filesystem::g_create_directory(cache_dir(), g_abort);
        }
        std::unordered_map<std::string, std::string> found;
        for (const auto& [key, value] : cache) {
            if (!value.empty()) found[key] = value;
        }
        nlohmann::json j = found;
        std::string text = j.dump(2);
        file::ptr f;
        std::string tmp = std::string(cache_file().c_str()) + ".tmp";
        filesystem::g_open_write_new(f, tmp.c_str(), g_abort);
        f->write_object(text.data(), text.size(), g_abort);
        f.release();
        if (filesystem::g_exists(cache_file(), g_abort)) filesystem::g_remove(cache_file(), g_abort);
        filesystem::g_move(tmp.c_str(), cache_file(), g_abort);
    } catch(const std::exception& e) {
        FB2K_console_print("Could not save covers cache: ", e.what());
    }
    
}
