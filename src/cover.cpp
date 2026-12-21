#include <algorithm>
#include <set>
#include <SDK/foobar2000.h>
#include <SDK/album_art.h>
#include <SDK/http_client.h>
#include <nlohmann/json.hpp>
#include "cover.h"

namespace {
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
}

std::string fetch(const std::string& url, abort_callback& abort, int max_attempts = 5) {
    for (int attempt = 1; ; attempt++) {
        try {
            auto request = http_client::get()->create_request("GET");
            request->add_header("User-Agent", "foo_discord_rpc/0.1 (https://github.com/aless-op/foo_discord_rpc)");
            file::ptr reply = request->run(url.c_str(), abort);
            pfc::string8 text;
            reply->read_string_raw(text, abort);
            return std::string(text.c_str());
        } catch (const std::exception& e) {
            if (attempt >= max_attempts || std::string(e.what()).find("503") == std::string::npos) {
                throw;
            } else {
                FB2K_console_print("503, retrying: ", url.c_str());
                abort.sleep((std::min)(2.0 * attempt, 10.0));
            }
        }
    }
}

std::string find_cover(const char* artist, const char* album, bool& definitive) {
    definitive = false;
    bool clean = true;
    try {
        std::string query = "release:\"" + std::string(album) + "\" AND artist:\"" + std::string(artist) + "\"";
        std::string url = "https://musicbrainz.org/ws/2/release/?query=" + url_encode(query.c_str()) + "&fmt=json&limit=5";
        abort_callback_dummy abort;
        std::string body = fetch(url, abort);
        std::set<std::string> tried_groups;
        auto data = nlohmann::json::parse(body);
        for (const auto& item : data.at("releases")) {
            std::string id = item.value("id", "");
            std::string title = item.value("title", "");
            std::string date = item.value("date", "");
            if (item.contains("release-group")) {
                std::string group_id = item["release-group"].value("id", "");

                if (!group_id.empty() && tried_groups.insert(group_id).second) {
                    try {
                        std::string coverUrl = "https://coverartarchive.org/release-group/" + group_id + "/front-500";

                        fetch(coverUrl, abort, 8);

                        FB2K_console_print("Release-group cover retrieved: ", title.c_str());

                        definitive = true;
                        return coverUrl;

                    } catch (const std::exception& e) {
                        std::string message = e.what();

                        if (message.find("404") == std::string::npos) {
                            FB2K_console_print("Release-group cover request failed: ", e.what());
                        }
                    }
                }
            }
            FB2K_console_print("Candidate: ", title.c_str(), " | ", date.c_str(), " | ", id.c_str());
            abort.sleep(1.0);
            try {
                std::string coverUrl = "https://coverartarchive.org/release/" + id + "/front-500";
                fetch(coverUrl, abort, 8);
                FB2K_console_print("Cover retrieved for: ", title.c_str());
                definitive = true;
                return coverUrl;
            } catch (const std::exception& e) {
                std::string message = e.what();
                if (message.find("404") != std::string::npos) {
                    clean = false;
                    break;
                }
                FB2K_console_print("Cover request failed on release ", title.c_str(), ": ", e.what());
            }
        }
    } catch (const std::exception& e) {
        clean = false;
        FB2K_console_print("Cover request failed: ", e.what());
    }
    definitive = clean;
    return "";
}
