#include <SDK/foobar2000.h>
#include "settings.h"

namespace {
    constexpr GUID guid_details_pattern = { 0x0e058305, 0xb7ec, 0x4ef4, { 0xbc, 0x79, 0x93, 0x7f, 0xd9, 0x54, 0x78, 0x47 } };
    cfg_string cfg_details_pattern(guid_details_pattern, default_details_pattern);

    constexpr GUID guid_state_pattern = { 0x14442892, 0xa6a9, 0x4b5e, { 0xa1, 0x94, 0xdc, 0xf0, 0x56, 0x0e, 0xdb, 0xc1 } };
    cfg_string cfg_state_pattern(guid_state_pattern, default_state_pattern);

    constexpr GUID guid_large_text_pattern = { 0x3ed8d096, 0xdfa5, 0x4b85, { 0xb2, 0x0e, 0x31, 0xaf, 0xbb, 0x27, 0x8a, 0x50 } };
    cfg_string cfg_large_text_pattern(guid_large_text_pattern, default_large_text_pattern);

    constexpr GUID guid_name_pattern = { 0x87fdca35, 0x4724, 0x4880, { 0x84, 0x48, 0xe8, 0x10, 0xae, 0x48, 0x9a, 0x4a } };
    cfg_string cfg_name_pattern(guid_name_pattern, default_name_pattern);

    constexpr GUID guid_status_display = { 0x90e2468a, 0x8de3, 0x4e75, { 0x84, 0x2f, 0x0b, 0x01, 0x59, 0x77, 0x44, 0xef } };
    cfg_int cfg_status_display(guid_status_display, default_status_display);

    constexpr GUID guid_use_itunes = { 0x86ac8e5f, 0xb218, 0x4544, { 0x9b, 0x67, 0xc9, 0x66, 0x05, 0xc1, 0x1e, 0xdb } };
    cfg_bool cfg_use_itunes(guid_use_itunes, default_use_itunes);

    constexpr GUID guid_use_musicbrainz = { 0x7b3e20ac, 0xae9d, 0x4f3a, { 0xb4, 0x75, 0x00, 0xcc, 0x69, 0x6d, 0x63, 0x44 } };
    cfg_bool cfg_use_musicbrainz(guid_use_musicbrainz, default_use_musicbrainz);

    constexpr GUID guid_prefer_mb_release_cover = { 0x8563d147, 0xc40a, 0x4625, { 0x9a, 0x80, 0xe2, 0x49, 0xd8, 0xb1, 0x49, 0xd7 } };
    cfg_bool cfg_prefer_mb_release_cover(guid_prefer_mb_release_cover, default_prefer_mb_release_cover);

    constexpr GUID guid_compare_embedded = { 0x79c75469, 0xf4ec, 0x456c, { 0xa3, 0x97, 0xe4, 0x93, 0xe7, 0x5d, 0x8c, 0x54 } };
    cfg_bool cfg_compare_embedded(guid_compare_embedded, default_compare_embedded);

    constexpr GUID guid_show_links = { 0xddbbcd9f, 0xb092, 0x475a, { 0x82, 0xce, 0xa5, 0xbf, 0x5c, 0x5b, 0x08, 0xf9 } };
    cfg_bool cfg_show_links(guid_show_links, default_show_links);

    constexpr GUID guid_link_details = { 0xe5019771, 0x9a6d, 0x4598, { 0xa4, 0x56, 0x55, 0x3c, 0x88, 0x64, 0x72, 0x59 } };
    cfg_int cfg_link_details(guid_link_details, default_link_details);

    constexpr GUID guid_link_state = { 0xb509d778, 0x0489, 0x419d, { 0xa3, 0x50, 0x57, 0xe7, 0x38, 0x8d, 0x20, 0xab } };
    cfg_int cfg_link_state(guid_link_state, default_link_state);

    constexpr GUID guid_link_large_text = { 0xff76e447, 0x13c9, 0x474c, { 0x9c, 0xca, 0x0b, 0xe9, 0xa9, 0x4a, 0x60, 0xc3 } };
    cfg_int cfg_link_large_text(guid_link_large_text, default_link_large_text);

    int link_value(int64_t v, int fallback) {
        return (v >= 0 && v <= 3) ? static_cast<int>(v) : fallback;
    }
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

bool settings_use_itunes() {
    return cfg_use_itunes.get();
}

void settings_set_use_itunes(bool value) {
    cfg_use_itunes.set(value);
}

bool settings_use_musicbrainz() {
    return cfg_use_musicbrainz.get();
}

void settings_set_use_musicbrainz(bool value) {
    cfg_use_musicbrainz.set(value);
}

bool settings_prefer_mb_release_cover() {
    return cfg_prefer_mb_release_cover.get();
}

void settings_set_prefer_mb_release_cover(bool value) {
    cfg_prefer_mb_release_cover.set(value);
}

bool settings_compare_embedded() {
    return cfg_compare_embedded.get();
}

void settings_set_compare_embedded(bool value) {
    cfg_compare_embedded.set(value);
}

bool settings_show_links() {
    return cfg_show_links.get();
}

void settings_set_show_links(bool value) {
    cfg_show_links.set(value);
}

int settings_link_details() {
    return link_value(cfg_link_details.get(), default_link_details);
}

void settings_set_link_details(int value) {
    cfg_link_details.set(value);
}

int settings_link_state() {
    return link_value(cfg_link_state.get(), default_link_state);
}

void settings_set_link_state(int value) {
    cfg_link_state.set(value);
}

int settings_link_large_text() {
    return link_value(cfg_link_large_text.get(), default_link_large_text);
}

void settings_set_link_large_text(int value) {
    cfg_link_large_text.set(value);
}
