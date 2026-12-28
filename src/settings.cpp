#include <SDK/foobar2000.h>
#include "settings.h"

namespace {
    constexpr GUID guid_details_pattern = { 0x0e058305, 0xb7ec, 0x4ef4, { 0xbc, 0x79, 0x93, 0x7f, 0xd9, 0x54, 0x78, 0x47 } };
    cfg_string cfg_details_pattern(guid_details_pattern, "$if2($meta(title),%filename%)");

    constexpr GUID guid_state_pattern = { 0x14442892, 0xa6a9, 0x4b5e, { 0xa1, 0x94, 0xdc, 0xf0, 0x56, 0x0e, 0xdb, 0xc1 } };
    cfg_string cfg_state_pattern(guid_state_pattern, "$meta(artist)");

    constexpr GUID guid_large_text_pattern = { 0x3ed8d096, 0xdfa5, 0x4b85, { 0xb2, 0x0e, 0x31, 0xaf, 0xbb, 0x27, 0x8a, 0x50 } };
    cfg_string cfg_large_text_pattern(guid_large_text_pattern, "$meta(album)");

    constexpr GUID guid_name_pattern = { 0x87fdca35, 0x4724, 0x4880, { 0x84, 0x48, 0xe8, 0x10, 0xae, 0x48, 0x9a, 0x4a } };
    cfg_string cfg_name_pattern(guid_name_pattern, "foobar2000");

    constexpr GUID guid_status_display = { 0x90e2468a, 0x8de3, 0x4e75, { 0x84, 0x2f, 0x0b, 0x01, 0x59, 0x77, 0x44, 0xef } };
    cfg_int cfg_status_display(guid_status_display, 2);
}

pfc::string8 settings_details_pattern() {
    return cfg_details_pattern.get();
}

void settings_set_details_pattern(const char* pattern) {
    cfg_details_pattern.set(pattern);
}

pfc::string8 settings_state_pattern() {
    return cfg_state_pattern.get();
}

void settings_set_state_pattern(const char* pattern) {
    cfg_state_pattern.set(pattern);
}
pfc::string8 settings_large_text_pattern() {
    return cfg_large_text_pattern.get();
}

void settings_set_large_text_pattern(const char* pattern) {
    cfg_large_text_pattern.set(pattern);
}
pfc::string8 settings_name_pattern() {
    return cfg_name_pattern.get();
}

void settings_set_name_pattern(const char* pattern) {
    cfg_name_pattern.set(pattern);
}

int settings_status_display() {
    int64_t v = cfg_status_display.get();
    return (v >= 0 && v <= 2) ? static_cast<int>(v) : 2;
}

void settings_set_status_display(int value) {
    cfg_status_display.set(value);
}
