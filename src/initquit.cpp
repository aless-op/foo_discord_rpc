#include <SDK/foobar2000.h>

namespace {

class discord_initquit : public initquit {
public:
    void on_init() override {
        FB2K_console_print("Discord RPC: started");
    }
    void on_quit() override {
        FB2K_console_print("Discord RPC: closing");
    }
};

FB2K_SERVICE_FACTORY(discord_initquit);

}