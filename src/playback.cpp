#include <SDK/foobar2000.h>
#include "discord_rpc.h"

namespace {

pfc::string8 format_track(metadb_handle_ptr track, const char* pattern) {
        titleformat_object::ptr script;
        titleformat_compiler::get()->compile_safe(script, pattern);

        pfc::string8 text;
        track->format_title(nullptr, text, script, nullptr);

        return text;
}

class discord_playback : public play_callback_static {
public:
    unsigned get_flags() override {
        return flag_on_playback_new_track | flag_on_playback_pause | flag_on_playback_stop;
    }

    void on_playback_new_track(metadb_handle_ptr p_track) override {
        pfc::string8 title = format_track(p_track, "%title%");
        pfc::string8 artist = format_track(p_track, "%artist%");
        pfc::string8 album = format_track(p_track, "%album%");
        discord_update(title.c_str(), artist.c_str(), album.c_str(), p_track->get_length());
    }

    void on_playback_starting(play_control::t_track_command, bool) override {}
    void on_playback_stop(play_control::t_stop_reason p_reason) override {
        if (p_reason != play_control::stop_reason_starting_another) {
            FB2K_console_print("Playback stopped");
        }
    }
    void on_playback_seek(double) override {}
    void on_playback_pause(bool p_state) override {
        if (p_state) {
            FB2K_console_print("Playback paused");
        } else {
            FB2K_console_print("Playback resumed");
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