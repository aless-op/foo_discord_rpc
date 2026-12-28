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