#pragma once
#include <string>
#include <unordered_map>

std::string find_cover(const char* artist, const char* album, bool& definitive);
void cover_cache_load(std::unordered_map<std::string, std::string>& out);
void cover_cache_save(const std::unordered_map<std::string, std::string>& cache);