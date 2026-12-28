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