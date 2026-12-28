#pragma once
#include <string>

void discord_start();
void discord_stop();

struct PresenceInfo {
    std::string title, artist, album;
    std::string details, state, large_text;
    std::string name;
    int status_display = 2;
    double length = 0;
    double position = 0;
    std::string cover;
    bool links = true;
};

void discord_update(const PresenceInfo& info);
void discord_clear();