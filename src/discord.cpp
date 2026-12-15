#define DISCORDPP_IMPLEMENTATION
#include "discordpp.h"
#include "discord_rpc.h"
#include <SDK/foobar2000.h>
#include <memory>
#include <string>
#include <format>
#include <cctype>
#include <chrono>

namespace {
    constexpr uint64_t application_id = 1579917545056632845;
    std::shared_ptr<discordpp::Client> client;

    UINT_PTR timer_id = 0;
    void CALLBACK run_discord_callbacks(HWND, UINT, UINT_PTR, DWORD) {
        discordpp::RunCallbacks();
    }

    std::string url_encode(const char* text){
        std::string result;
        for (const char* p = text; *p != '\0'; ++p) {
            unsigned char c = *p;
            if (std::isalnum(c) | c == '-' | c == '_' | c == '.' | c == '~') {
                result += c;
            } else if (c == '\0') {
                result += '+';
            } else {
                result += std::format("%{:02X}", c);
            }
        }
        return result;
    }
}

void discord_start() {
    client = std::make_shared<discordpp::Client>();
    client->SetApplicationId(application_id);
    timer_id = SetTimer(nullptr, 0, 100, run_discord_callbacks);
}

void discord_stop() {
    client.reset();
    KillTimer(nullptr, timer_id);
}

void discord_update(const char* title, const char* artist, const char* album, double length, double position) {
    std::string artist_url = "https://www.last.fm/music/" + url_encode(artist);
    std::string track_url = artist_url + "/_/" + url_encode(title);
    std::string album_url = artist_url + "/" + url_encode(album);

    auto now = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::system_clock::now().time_since_epoch()).count();

    discordpp::Activity activity;
    activity.SetType(discordpp::ActivityTypes::Listening);
    activity.SetName("foobar2000");
    activity.SetDetails(title);
    activity.SetDetailsUrl(track_url);
    activity.SetState(artist);
    activity.SetStateUrl(artist_url);
    activity.SetStatusDisplayType(discordpp::StatusDisplayTypes::State);
    
    discordpp::ActivityAssets assets;
    assets.SetLargeImage("placeholder");
    assets.SetLargeText(album);
    assets.SetLargeUrl(album_url);
    activity.SetAssets(assets);

    if (length > 0) {
        discordpp::ActivityTimestamps timestamps;
        auto start = now - static_cast<int64_t>(position * 1000);
        timestamps.SetStart(start);
        timestamps.SetEnd(start + static_cast<int64_t>(length * 1000));
        activity.SetTimestamps(timestamps);
    }

    client->UpdateRichPresence(activity, [](discordpp::ClientResult result) {
        if (result.Successful()) {
            FB2K_console_print("Discord RPC started");
        } else {
            FB2K_console_print("Discord RPC error: ", result.ToString().c_str());
        }
    });
}

void discord_clear() {
    if (client) {
        client->ClearRichPresence();
        FB2K_console_print("Discord RPC cleared");
    }
}
