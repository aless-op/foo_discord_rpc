#define DISCORDPP_IMPLEMENTATION
#include "discordpp.h"
#include <SDK/foobar2000.h>
#include <memory>
#include "discord_rpc.h"
#include <string>
#include <format>
#include <cctype>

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

void discord_update(const char* title, const char* artist, const char* album) {
    std::string artist_url = "https://www.last.fm/music/" + url_encode(artist);
    std::string track_url = artist_url + "/_/" + url_encode(title);
    std::string album_url = artist_url + "/" + url_encode(album);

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
    client->UpdateRichPresence(activity, [](discordpp::ClientResult result) {
        if (result.Successful()) {
            FB2K_console_print("Discord RPC started");
        } else {
            FB2K_console_print("Discord RPC error: ", result.ToString().c_str());
        }
    });
}
