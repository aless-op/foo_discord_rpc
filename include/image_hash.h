#pragma once
#include <cstdint>
#include <cstddef>
#include <string>
#include <SDK/foobar2000.h>

constexpr int hash_match_threshold = 10;

uint64_t dhash(const unsigned char* pixels, int w, int h);
bool image_hash(const void* data, size_t size, uint64_t& out);
int hash_distance(uint64_t a, uint64_t b);
bool embedded_hash(metadb_handle_ptr track, uint64_t& out);
bool url_hash(const std::string& url, abort_callback& abort, uint64_t& out, int attempts, uint64_t generation);