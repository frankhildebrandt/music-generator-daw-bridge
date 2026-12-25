#include "app/connection.h"

#include "app/user_error.h"
#include "platform/private_file.h"

#include <nlohmann/json.hpp>

#include <algorithm>
#include <array>
#include <cctype>
#include <charconv>
#include <fstream>

namespace bridge {
namespace {

using nlohmann::json;

constexpr std::string_view kScheme = "http://";
constexpr std::string_view kBearer = "Bearer ";
constexpr std::array<std::string_view, 3> kLoopbackHosts{"127.0.0.1", "localhost", "[::1]"};

std::string lowercase(std::string text) {
    std::transform(text.begin(), text.end(), text.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return text;
}

/// Clients copy either a whole JSON object or only its inner lines.
json parseObject(std::string_view text) {
    auto parsed = json::parse(text, nullptr, false);
    if (!parsed.is_object())
        parsed = json::parse("{" + std::string(text) + "}", nullptr, false);
    if (!parsed.is_object())
        throw UserError("Das ist keine MCP-Konfiguration aus Music Generator.");
    return parsed;
}

/// Pick the Music Generator entry from a client configuration, or the object itself.
json serverEntry(const json& root) {
    const auto servers = root.find("mcpServers");
    if (servers == root.end() || !servers->is_object() || servers->empty())
        return root;
    for (const auto& [name, entry] : servers->items())
        if (lowercase(name).find("music") != std::string::npos)
            return entry;
    return servers->front();
}

std::string stringAt(const json& object, const char* key) {
    const auto found = object.is_object() ? object.find(key) : object.end();
    return found != object.end() && found->is_string() ? found->get<std::string>() : std::string();
}

std::string authorizationOf(const json& entry) {
    if (const auto token = stringAt(entry, "token"); !token.empty())
        return std::string(kBearer) + token;
    if (const auto headers = entry.find("headers"); headers != entry.end() && headers->is_object())
        for (const auto& [name, value] : headers->items())
            if (lowercase(name) == "authorization" && value.is_string())
                return value.get<std::string>();
    return {};
}

bool isBearer(std::string_view value) {
    if (value.substr(0, kBearer.size()) != kBearer || value.size() == kBearer.size())
        return false;
    value.remove_prefix(kBearer.size());
    return std::all_of(value.begin(), value.end(),
                       [](unsigned char c) { return std::isgraph(c) != 0; });
}

/// Split `http://host:port/path` and refuse everything that would leave this computer.
void readAddress(std::string_view url, Connection& connection) {
    if (url.empty())
        throw UserError("In der Konfiguration fehlt die MCP-Adresse.");
    const auto local = UserError("Die Bridge verbindet sich nur mit diesem Rechner. In Music Generator "
                                 "unter Einstellungen → MCP „Dieser Rechner“ wählen und neu kopieren.");
    if (url.substr(0, kScheme.size()) != kScheme)
        throw local;
    url.remove_prefix(kScheme.size());

    const auto slash = std::min(url.find('/'), url.size());
    const auto authority = url.substr(0, slash);
    connection.path = slash < url.size() ? std::string(url.substr(slash)) : "/";

    const auto colon = authority.rfind(':');
    const auto host = authority.substr(0, colon);
    if (std::find(kLoopbackHosts.begin(), kLoopbackHosts.end(), host) == kLoopbackHosts.end())
        throw local;
    connection.host = host;

    const auto port = colon == std::string_view::npos ? std::string_view("80") : authority.substr(colon + 1);
    const auto end = port.data() + port.size();
    const auto [read, error] = std::from_chars(port.data(), end, connection.port);
    if (error != std::errc() || read != end || connection.port < 1 || connection.port > 65535)
        throw UserError("Der Port in der MCP-Adresse ist ungültig.");
}

} // namespace

Connection parseConnection(std::string_view clientConfiguration) {
    const auto entry = serverEntry(parseObject(clientConfiguration));
    Connection connection;
    readAddress(stringAt(entry, "url"), connection);
    connection.authorization = authorizationOf(entry);
    if (!isBearer(connection.authorization))
        throw UserError("In der Konfiguration fehlt der Zugangsschlüssel.");
    return connection;
}

ConnectionStore::ConnectionStore(std::filesystem::path directory)
    : file_(std::move(directory) / "connection.json") {}

std::optional<Connection> ConnectionStore::load() const {
    std::ifstream stream(file_, std::ios::binary);
    if (!stream)
        return std::nullopt;
    const std::string text((std::istreambuf_iterator<char>(stream)), {});
    try {
        return parseConnection(text);
    } catch (const UserError&) {
        return std::nullopt;
    }
}

void ConnectionStore::save(const Connection& connection) const {
    const json content{
        {"url", std::string(kScheme) + connection.host + ":" + std::to_string(connection.port) + connection.path},
        {"headers", {{"Authorization", connection.authorization}}},
    };
    writePrivateFile(file_, content.dump(2));
}

} // namespace bridge
