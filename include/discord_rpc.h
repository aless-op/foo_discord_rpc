#pragma once

void discord_start();
void discord_stop();

void discord_update(const char* title, const char* display_title, const char* artist, const char* album, double length, double position, const char* cover_url);
void discord_clear();