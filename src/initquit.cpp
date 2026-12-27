#include <SDK/foobar2000.h>
#include "discord_rpc.h"
#include "settings.h"

namespace
{

    class discord_initquit : public initquit
    {
    public:
        void on_init() override
        {
            discord_start();
            FB2K_console_print("Details pattern: ", settings_details_pattern().c_str());
            settings_set_state_pattern("$meta(artist)");
            settings_set_large_text_pattern("$meta(album)");
            settings_set_name_pattern("foobar2000");
        }
        void on_quit() override
        {
            discord_stop();
        }
    };

    FB2K_SERVICE_FACTORY(discord_initquit);

}