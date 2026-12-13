#include <SDK/foobar2000.h>
#include "discord_rpc.h"

namespace {

class discord_initquit : public initquit {
public:
    void on_init() override {
        FB2K_console_print("Discord RPC: started");
        discord_start();
    }
    void on_quit() override {
        FB2K_console_print("Discord RPC: closing");
        discord_stop();
    }
};

FB2K_SERVICE_FACTORY(discord_initquit);

}