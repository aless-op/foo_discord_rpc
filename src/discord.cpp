#define DISCORDPP_IMPLEMENTATION
#include "discordpp.h"
#include <memory>
#include "discord_rpc.h"

namespace {
    constexpr uint64_t application_id = 1579917545056632845;
    std::shared_ptr<discordpp::Client> client;
}

void discord_start() {
    client = std::make_shared<discordpp::Client>();
    client->SetApplicationId(application_id);
}

void discord_stop() {
    client.reset();
}