#pragma once
#include <SDK/foobar2000.h>

pfc::string8 settings_details_pattern();
void settings_set_details_pattern(const char* pattern);

pfc::string8 settings_state_pattern();
void settings_set_state_pattern(const char* pattern);

pfc::string8 settings_large_text_pattern();
void settings_set_large_text_pattern(const char* pattern);

pfc::string8 settings_name_pattern();
void settings_set_name_pattern(const char* pattern);

int settings_status_display();
void settings_set_status_display(int value);

bool settings_use_itunes();
void settings_set_use_itunes(bool value);

bool settings_use_musicbrainz();
void settings_set_use_musicbrainz(bool value);

bool settings_prefer_mb_release_cover();
void settings_set_prefer_mb_release_cover(bool value);

bool settings_compare_embedded();
void settings_set_compare_embedded(bool value);

bool settings_show_links();
void settings_set_show_links(bool value);

int settings_link_details();
void settings_set_link_details(int value);

int settings_link_state();
void settings_set_link_state(int value);

int settings_link_large_text();
void settings_set_link_large_text(int value);

inline constexpr const char* default_details_pattern = "$if2($meta(title),%filename%)";
inline constexpr const char* default_state_pattern = "$meta(artist)";
inline constexpr const char* default_large_text_pattern = "$meta(album)";
inline constexpr const char* default_name_pattern = "foobar2000";
inline constexpr int default_status_display = 2;
inline constexpr bool default_use_itunes = true;
inline constexpr bool default_use_musicbrainz = true;
inline constexpr bool default_prefer_mb_release_cover = false;
inline constexpr bool default_compare_embedded = true;
inline constexpr bool default_show_links = true;
// 0 = no link, 1 = Last.fm track page, 2 = artist page, 3 = album page
inline constexpr int default_link_details = 1;
inline constexpr int default_link_state = 2;
inline constexpr int default_link_large_text = 3;