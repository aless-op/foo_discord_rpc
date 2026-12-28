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
        }
        void on_quit() override
        {
            discord_stop();
        }
    };

    FB2K_SERVICE_FACTORY(discord_initquit);

}