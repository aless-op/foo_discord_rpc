#include <SDK/foobar2000.h>
#include <SDK/app_close_blocker.h>
#include "discord_rpc.h"
#include "cover.h"

namespace {

pfc::string8 format_track(metadb_handle_ptr track, const char* pattern) {
        titleformat_object::ptr script;
        titleformat_compiler::get()->compile_safe(script, pattern);

        pfc::string8 text;
        track->format_title(nullptr, text, script, nullptr);

        return text;
}

void send_presence(metadb_handle_ptr track, double position, const char* cover = "") {
    pfc::string8 title = format_track(track, "$meta(title)");
    pfc::string8 display_title = format_track(track, "$if2($meta(title),%filename%)");
    pfc::string8 artist = format_track(track, "$meta(artist)");
    pfc::string8 album = format_track(track, "$meta(album)");
    discord_update(title.c_str(), display_title.c_str(), artist.c_str(), album.c_str(), track->get_length(), position, cover);
}

class discord_playback : public play_callback_static {
public:
    unsigned get_flags() override {
        return flag_on_playback_new_track | flag_on_playback_pause | flag_on_playback_stop | flag_on_playback_seek;
    }

    void on_playback_new_track(metadb_handle_ptr p_track) override {
        pfc::string8 artist = format_track(p_track, "$meta(artist)");
        pfc::string8 album = format_track(p_track, "$meta(album)");
        std::string artistCopy = artist.c_str();
        std::string albumCopy = album.c_str();

        fb2k::splitTask([artistCopy, albumCopy, p_track] {
            std::string cover = find_cover(artistCopy.c_str(), albumCopy.c_str());
            if (!cover.empty()) {
                fb2k::inMainThread([p_track, cover] {
                    metadb_handle_ptr now;
                    auto pc = playback_control::get();
                    if ((!pc->get_now_playing(now) || now != p_track) || pc->is_paused()) {
                        return;
                    } else {
                        send_presence(p_track, pc->playback_get_position(), cover.c_str());
                    }
                });
            }
        });
        auto pc = playback_control::get();
        if (pc->is_paused()) return;
        send_presence(p_track, 0);
    }

    void on_playback_starting(play_control::t_track_command, bool) override {}

    void on_playback_stop(play_control::t_stop_reason p_reason) override {
        if (p_reason != play_control::stop_reason_starting_another) {
            FB2K_console_print("Playback stopped");
            discord_clear();
        }
    }

    void on_playback_seek(double seek) override {
        metadb_handle_ptr track;
        auto pc = playback_control::get();
        if (pc->get_now_playing(track)) {
            if (!pc->is_paused()) {
                send_presence(track, seek);
            }
        }
    }

    void on_playback_pause(bool p_state) override {
        if (p_state) {
            FB2K_console_print("Playback paused");
            discord_clear();
        } else {
            FB2K_console_print("Playback resumed");
            metadb_handle_ptr track;
            auto pc = playback_control::get();
            if (pc->get_now_playing(track)) {
                send_presence(track, pc->playback_get_position());
            }
        }
    }

    void on_playback_edited(metadb_handle_ptr) override {}
    void on_playback_dynamic_info(const file_info&) override {}
    void on_playback_dynamic_info_track(const file_info&) override {}
    void on_playback_time(double) override {}
    void on_volume_change(float) override {}
};

FB2K_SERVICE_FACTORY(discord_playback);

}