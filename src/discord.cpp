#define DISCORDPP_IMPLEMENTATION
#include "discordpp.h"
#include <SDK/foobar2000.h>
#include <memory>
#include "discord_rpc.h"

namespace {
    constexpr uint64_t application_id = 1579917545056632845;
    std::shared_ptr<discordpp::Client> client;

    UINT_PTR timer_id = 0;
    void CALLBACK run_discord_callbacks(HWND, UINT, UINT_PTR, DWORD) {
        discordpp::RunCallbacks();
    }
}

void discord_start() {
    client = std::make_shared<discordpp::Client>();
    client->SetApplicationId(application_id);
    timer_id = SetTimer(nullptr, 0, 100, run_discord_callbacks);

    discordpp::Activity activity;
    activity.SetType(discordpp::ActivityTypes::Listening);
    activity.SetName("foobar2000");
    activity.SetDetails("Test details");
    activity.SetDetailsUrl("https://www.last.fm/music/%E3%81%9A%E3%81%A3%E3%81%A8%E7%9C%9F%E5%A4%9C%E4%B8%AD%E3%81%A7%E3%81%84%E3%81%84%E3%81%AE%E3%81%AB%E3%80%82/_/%E3%83%A1%E3%83%87%E3%82%A3%E3%82%A2%E3%83%8E%E3%83%BC%E3%83%81%E3%82%A7");
    activity.SetState("Test state");
    activity.SetStateUrl("https://www.last.fm/music/%E3%81%9A%E3%81%A3%E3%81%A8%E7%9C%9F%E5%A4%9C%E4%B8%AD%E3%81%A7%E3%81%84%E3%81%84%E3%81%AE%E3%81%AB%E3%80%82");
    activity.SetStatusDisplayType(discordpp::StatusDisplayTypes::State);
    
    discordpp::ActivityAssets assets;
    assets.SetLargeImage("placeholder");
    assets.SetLargeText("Test large text");
    assets.SetLargeUrl("https://www.last.fm/music/%E3%81%9A%E3%81%A3%E3%81%A8%E7%9C%9F%E5%A4%9C%E4%B8%AD%E3%81%A7%E3%81%84%E3%81%84%E3%81%AE%E3%81%AB%E3%80%82/%E5%BD%A2%E8%97%BB%E5%9C%9F");
    activity.SetAssets(assets);
    client->UpdateRichPresence(activity, [](discordpp::ClientResult result) {
        if (result.Successful()) {
            FB2K_console_print("Discord RPC started");
        } else {
            FB2K_console_print("Discord RPC error: ", result.ToString().c_str());
        }
    });
}

void discord_stop() {
    client.reset();
    KillTimer(nullptr, timer_id);
}