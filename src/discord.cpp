#define DISCORDPP_IMPLEMENTATION
#include <cctype>
#include <chrono>
#include <cstring>
#include <format>
#include <memory>
#include <string>
#include <SDK/foobar2000.h>
#include "discordpp.h"
#include "cover.h"
#include "discord_rpc.h"

namespace
{
    constexpr uint64_t application_id = 1579917545056632845;
    std::shared_ptr<discordpp::Client> client;

    UINT_PTR timer_id = 0;
    void CALLBACK run_discord_callbacks(HWND, UINT, UINT_PTR, DWORD)
    {
        discordpp::RunCallbacks();
    }

    std::string url_encode(const char *text)
    {
        std::string result;
        for (const char *p = text; *p != '\0'; ++p)
        {
            unsigned char c = *p;
            if (std::isalnum(c) || c == '-' || c == '_' || c == '.' || c == '~')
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

    int char_count(const char *text)
    {
        int count = 0;
        for (const char *p = text; *p != '\0'; ++p)
        {
            unsigned char c = *p;
            if ((c & 0xC0) != 0x80)
            {
                count++;
            }
        }
        return count;
    }

    constexpr const char *padding = "\xE2\x80\x8B";
    std::string validate(const char *text, const char *fallback)
    {
        int length = char_count(text);
        if (length == 0)
        {
            return fallback;
        }
        else if (length == 1)
        {
            return std::string(text) + padding;
        }
        else if (length > 128)
        {
            int counter = 0;
            for (size_t i = 0; text[i] != '\0'; ++i)
            {
                unsigned char c = text[i];
                if ((c & 0xC0) != 0x80)
                {
                    if (counter == 128)
                    {
                        return std::string(text, i);
                    }
                    counter++;
                }
            }
            return text;
        }
        else
        {
            return text;
        }
    }
}

void discord_start()
{
    client = std::make_shared<discordpp::Client>();
    client->SetApplicationId(application_id);
    timer_id = SetTimer(nullptr, 0, 100, run_discord_callbacks);
}

void discord_stop()
{
    cover_shutdown();
    KillTimer(nullptr, timer_id);
    client.reset();
}

void discord_update(const PresenceInfo& info)
{
    if (!client)
        return;

    const char* title = info.title.c_str();
    const char* artist = info.artist.c_str();
    const char* album = info.album.c_str();
    const char* cover_url = info.cover.c_str();
    double length = info.length;
    double position = info.position;
    bool has_title = char_count(title) > 0;
    bool has_artist = char_count(artist) > 0;
    bool has_album = char_count(album) > 0;

    std::string artist_url = "https://www.last.fm/music/" + url_encode(artist);
    std::string track_url = artist_url + "/_/" + url_encode(title);
    std::string album_url = artist_url + "/" + url_encode(album);

    auto link_for = [&](int kind) -> std::string {
        if (!info.links || !has_artist) return "";
        std::string url;
        if (kind == 1 && has_title) url = track_url;
        else if (kind == 2) url = artist_url;
        else if (kind == 3 && has_album) url = album_url;
        return url.size() <= 256 ? url : "";
    };

    auto now = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::system_clock::now().time_since_epoch()).count();

    discordpp::Activity activity;
    activity.SetType(discordpp::ActivityTypes::Listening);
    activity.SetName(validate(info.name.c_str(), "foobar2000"));
    activity.SetDetails(validate(info.details.c_str(), "Unknown title"));
    std::string details_link = link_for(info.link_details);
    if (!details_link.empty()) {
        activity.SetDetailsUrl(details_link);
    }
    activity.SetState(validate(info.state.c_str(), "Unknown artist"));
    std::string state_link = link_for(info.link_state);
    if (!state_link.empty()) {
        activity.SetStateUrl(state_link);
    }
    auto status_type = discordpp::StatusDisplayTypes::State;
    if (info.status_display == 0) status_type = discordpp::StatusDisplayTypes::Name;
    else if (info.status_display == 1) status_type = discordpp::StatusDisplayTypes::Details;
    activity.SetStatusDisplayType(status_type);

    discordpp::ActivityAssets assets;
    if (cover_url[0] != '\0' && std::strlen(cover_url) <= 256)
    {
        assets.SetLargeImage(cover_url);
    }
    else
    {
        assets.SetLargeImage("placeholder");
    }
    std::string large_text = validate(info.large_text.c_str(), "");
    if (!large_text.empty()) {
        assets.SetLargeText(large_text);
    }
    std::string large_text_link = link_for(info.link_large_text);
    if (!large_text_link.empty()) {
        assets.SetLargeUrl(large_text_link);
    }
    activity.SetAssets(assets);

    if (length > 0)
    {
        discordpp::ActivityTimestamps timestamps;
        auto start = now - static_cast<int64_t>(position * 1000);
        timestamps.SetStart(start);
        timestamps.SetEnd(start + static_cast<int64_t>(length * 1000));
        activity.SetTimestamps(timestamps);
    }

    client->UpdateRichPresence(activity, [](discordpp::ClientResult result)
                               {
        if (result.Successful()) {
        } else {
            FB2K_console_print("Discord RPC error: ", result.ToString().c_str());
            if (client) {
                client->ClearRichPresence();
            }
        } });
}

void discord_clear()
{
    if (client)
    {
        client->ClearRichPresence();
    }
}
