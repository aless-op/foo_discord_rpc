#pragma once
#include <cstdint>
#include <string>
#include <unordered_map>
#include <vector>
#include <SDK/foobar2000.h>

void cover_shutdown();
std::string fetch(const std::string &url, abort_callback &abort, int max_attempts = 5, uint64_t generation = 0, const char *label = "request");
struct CoverOptions {
    bool use_itunes = true;
    bool use_musicbrainz = true;
    bool prefer_release = false;
    bool compare_embedded = true;
};
std::string find_cover(const char *mbid, const char *group_mbid, const char *artist, const char *album, bool &definitive, uint64_t generation, bool has_embedded, uint64_t embedded, const CoverOptions& options);
uint64_t cover_new_generation();
void cover_cache_load(std::unordered_map<std::string, std::string> &out);
void cover_cache_save(const std::unordered_map<std::string, std::string> &cache);