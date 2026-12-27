#define STB_IMAGE_IMPLEMENTATION
#define STBI_ONLY_JPEG
#define STBI_ONLY_PNG
#include <bit>
#include <cstdint>
#include <format>
#include <string>
#include <SDK/foobar2000.h>
#include <SDK/album_art.h>
#include "stb_image.h"
#include "cover.h"
#include "image_hash.h"

uint64_t dhash(const unsigned char *pixels, int w, int h)
{
    int grid[8][9];
    for (int y = 0; y < 8; y++)
    {
        for (int x = 0; x < 9; x++)
        {
            int x0 = x * w / 9, x1 = (x + 1) * w / 9;
            int y0 = y * h / 8, y1 = (y + 1) * h / 8;
            if (x1 == x0)
                x1 = x0 + 1;
            if (y1 == y0)
                y1 = y0 + 1;
            long long sum = 0;
            for (int yy = y0; yy < y1; yy++)
            {
                for (int xx = x0; xx < x1; xx++)
                {
                    sum += pixels[yy * w + xx];
                }
            }
            grid[y][x] = static_cast<int>(sum / ((x1 - x0) * (y1 - y0)));
        }
    }
    uint64_t hash = 0;
    for (int y = 0; y < 8; y++)
    {
        for (int x = 0; x < 8; x++)
        {
            hash = (hash << 1) | (grid[y][x] > grid[y][x + 1] ? 1 : 0);
        }
    }
    return hash;
}

bool image_hash(const void *data, size_t size, uint64_t &out)
{
    int w = 0, h = 0, channels = 0;
    unsigned char *pixels = stbi_load_from_memory(static_cast<const unsigned char *>(data), static_cast<int>(size), &w, &h, &channels, 1);
    if (!pixels)
        return false;
    out = dhash(pixels, w, h);
    stbi_image_free(pixels);
    return true;
}

int hash_distance(uint64_t a, uint64_t b)
{
    return std::popcount(a ^ b);
}

bool embedded_hash(metadb_handle_ptr track, uint64_t &out)
{
    try
    {
        abort_callback_dummy abort;
        metadb_handle_list items;
        items.add_item(track);
        pfc::list_t<GUID> ids;
        ids.add_item(album_art_ids::cover_front);
        auto manager = album_art_manager_v2::get()->open(items, ids, abort);
        album_art_data_ptr data = manager->query(album_art_ids::cover_front, abort);
        return image_hash(data->get_ptr(), data->get_size(), out);
    }
    catch (const std::exception &)
    {
        return false;
    }
}

bool url_hash(const std::string &url, abort_callback &abort, uint64_t &out, int attempts, uint64_t generation)
{
    std::string body = fetch(url, abort, attempts, generation, "cover image");
    return image_hash(body.data(), body.size(), out);
}