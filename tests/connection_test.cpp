#include "check.h"
#include "temp_folder.h"

#include "app/connection.h"

#include <fstream>

using namespace bridge;

namespace {

std::string entry(const std::string& url) {
    return R"("music-generator": {"url": ")" + url + R"(", "headers": {"authorization": "Bearer abc"}})";
}

} // namespace

TEST("reads a whole client configuration and its inner part") {
    for (const auto& text : {R"({"mcpServers": {)" + entry("http://127.0.0.1:32123/mcp") + "}}",
                             R"("mcpServers": {)" + entry("http://127.0.0.1:32123/mcp") + "}"}) {
        const auto connection = parseConnection(text);
        CHECK(connection.host == "127.0.0.1");
        CHECK(connection.port == 32123);
        CHECK(connection.path == "/mcp");
        CHECK(connection.authorization == "Bearer abc");
    }
} END_TEST

TEST("refuses addresses outside this computer") {
    for (const auto* const url : {"https://192.168.1.20:32123/mcp", "http://192.168.1.20:32123/mcp",
                                  "http://127.0.0.1.example.com:80/mcp", "http://127.0.0.1@example.com:80/mcp"})
        CHECK(!problemOf([&] { parseConnection(std::string(R"({"mcpServers": {)") + entry(url) + "}}"); }).empty());
} END_TEST

TEST("refuses text that is no configuration without repeating it") {
    const auto problem = problemOf([] { parseConnection("geheimes Passwort"); });
    CHECK(!problem.empty());
    CHECK(problem.find("geheim") == std::string::npos);
} END_TEST

TEST("keeps the connection readable for its user only") {
    const TempFolder folder;
    const ConnectionStore store(folder / "settings");
    CHECK(!store.load());
    store.save({"127.0.0.1", 32123, "/mcp", "Bearer abc"});
    store.save({"127.0.0.1", 32124, "/mcp", "Bearer def"});
    const auto loaded = store.load();
    CHECK(loaded && loaded->port == 32124 && loaded->authorization == "Bearer def");
    using std::filesystem::perms;
    const auto file = std::filesystem::status(folder / "settings/connection.json").permissions();
    CHECK((file & perms::all) == (perms::owner_read | perms::owner_write));
} END_TEST
