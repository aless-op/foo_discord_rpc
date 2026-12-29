#include <unordered_map>
#include <unordered_set>
#include <SDK/foobar2000.h>
#include "discord_rpc.h"
#include "cover.h"
#include "image_hash.h"
#include "presence.h"
#include "settings.h"

namespace
{

    std::unordered_map<std::string, std::string> cover_cache;
    std::unordered_set<std::string> pending;
    bool cache_loaded = false;

    constexpr const char *key_separator = " \xC2\xA6 ";

    std::string last_key;
    uint64_t current_generation = 0;

    pfc::string8 format_track(metadb_handle_ptr track, const char *pattern)
    {
        titleformat_object::ptr script;
        titleformat_compiler::get()->compile_safe(script, pattern);

        pfc::string8 text;
        track->format_title(nullptr, text, script, nullptr);

        return text;
    }

    void send_presence(metadb_handle_ptr track, double position, const char *cover = "")
    {
        PresenceInfo info;
        info.title = format_track(track, "$meta(title)").c_str();
        info.artist = format_track(track, "$meta(artist)").c_str();
        info.album = format_track(track, "$meta(album)").c_str();
        info.details = format_track(track, settings_details_pattern().c_str()).c_str();
        info.state = format_track(track, settings_state_pattern().c_str()).c_str();
        info.large_text = format_track(track, settings_large_text_pattern().c_str()).c_str();
        info.name = format_track(track, settings_name_pattern().c_str()).c_str();
        info.status_display = settings_status_display();
        info.length = track->get_length();
        info.position = position;
        info.cover = cover;
        info.links = settings_show_links();
        info.link_details = settings_link_details();
        info.link_state = settings_link_state();
        info.link_large_text = settings_link_large_text();
        discord_update(info);
    }

    void show_track(metadb_handle_ptr track, double position)
    {
        pfc::string8 artist = format_track(track, "$if2($meta(album artist),$meta(artist))");
        pfc::string8 album = format_track(track, "$meta(album)");
        pfc::string8 mbid = format_track(track, "$meta(musicbrainz_albumid)");
        pfc::string8 group_mbid = format_track(track, "$meta(musicbrainz_releasegroupid)");
        std::string artistCopy = artist.c_str();
        std::string albumCopy = album.c_str();
        std::string mbidCopy = mbid.c_str();
        std::string groupCopy = group_mbid.c_str();
        if (groupCopy.empty() && mbidCopy.empty() && (artistCopy.empty() || albumCopy.empty()))
        {
            send_presence(track, position);
            return;
        }
        if (!cache_loaded)
        {
            cache_loaded = true;
            cover_cache_load(cover_cache);
        }
        std::string key;
        if (!artistCopy.empty() && !albumCopy.empty())
        {
            key = artistCopy + key_separator + albumCopy;
        }
        else if (!groupCopy.empty())
        {
            key = "group:" + groupCopy;
        }
        else if (!mbidCopy.empty())
        {
            key = "mbid:" + mbidCopy;
        }
        else
        {
            send_presence(track, position);
            return;
        }
        if (key != last_key)
        {
            last_key = key;
            pending.clear();
            current_generation = cover_new_generation();
        }
        CoverOptions options;
        options.use_itunes = settings_use_itunes();
        options.use_musicbrainz = settings_use_musicbrainz();
        options.prefer_release = settings_prefer_mb_release_cover();
        options.compare_embedded = settings_compare_embedded();
        auto it = cover_cache.find(key);
        if (it != cover_cache.end())
        {
            send_presence(track, position, it->second.c_str());
            return;
        }
        else
        {
            send_presence(track, position);
            if (!options.use_itunes && !options.use_musicbrainz) return;
            if (pending.count(key))
                return;
            pending.insert(key);
            fb2k::splitTask([track, mbidCopy, groupCopy, artistCopy, albumCopy, key, generation = current_generation, options]
                            {
            uint64_t embedded = 0;
            bool has_embedded = options.compare_embedded && embedded_hash(track, embedded);
            bool definitive = false;
            std::string cover = find_cover(mbidCopy.c_str(), groupCopy.c_str(), artistCopy.c_str(), albumCopy.c_str(), definitive, generation, has_embedded, embedded, options);
            fb2k::inMainThread([cover, key, definitive, generation] {
                if (generation == current_generation) {
                    pending.erase(key);
                }
                if (definitive) {
                    cover_cache[key] = cover;
                    if (!cover.empty()) {
                        cover_cache_save(cover_cache);
                    }
                }
                if (key != last_key) return;
                metadb_handle_ptr now;
                auto pc = playback_control::get();
                if (!pc->get_now_playing(now) || pc->is_paused() || cover.empty()) {
                    return;
                }
                send_presence(now, pc->playback_get_position(), cover.c_str());
            }); });
        }
    }

    class discord_playback : public play_callback_static
    {
    public:
        unsigned get_flags() override
        {
            return flag_on_playback_new_track | flag_on_playback_pause | flag_on_playback_stop | flag_on_playback_seek;
        }

        void on_playback_new_track(metadb_handle_ptr p_track) override
        {
            auto pc = playback_control::get();
            if (pc->is_paused())
                return;
            show_track(p_track, 0);
        }

        void on_playback_starting(play_control::t_track_command, bool) override {}

        void on_playback_stop(play_control::t_stop_reason p_reason) override
        {
            if (p_reason != play_control::stop_reason_starting_another)
            {
                discord_clear();
            }
        }

        void on_playback_seek(double seek) override
        {
            metadb_handle_ptr track;
            auto pc = playback_control::get();
            if (pc->get_now_playing(track))
            {
                if (!pc->is_paused())
                {
                    show_track(track, seek);
                }
            }
        }

        void on_playback_pause(bool p_state) override
        {
            if (p_state)
            {
                discord_clear();
            }
            else
            {
                metadb_handle_ptr track;
                auto pc = playback_control::get();
                if (pc->get_now_playing(track))
                {
                    show_track(track, pc->playback_get_position());
                }
            }
        }

        void on_playback_edited(metadb_handle_ptr) override {}
        void on_playback_dynamic_info(const file_info &) override {}
        void on_playback_dynamic_info_track(const file_info &) override {}
        void on_playback_time(double) override {}
        void on_volume_change(float) override {}
    };

    FB2K_SERVICE_FACTORY(discord_playback);

}

void presence_refresh() {
    auto pc = playback_control::get();
    metadb_handle_ptr track;
    if (pc->get_now_playing(track) && !pc->is_paused()) {
        show_track(track, pc->playback_get_position());
    }
}
