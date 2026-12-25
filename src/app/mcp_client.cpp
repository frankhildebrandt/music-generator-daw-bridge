#include "app/mcp_client.h"

#include "app/user_error.h"
#include "version.h"

#include <httplib.h>

#include <sstream>

namespace bridge {
namespace {

using nlohmann::json;

constexpr auto kProtocolVersion = "2025-06-18";

json parseJson(const std::string& text) {
    auto parsed = json::parse(text, nullptr, false);
    if (parsed.is_discarded())
        throw UserError("Music Generator hat unverständlich geantwortet.");
    return parsed;
}

/// Find the answer in a JSON body or in the `data:` lines of an event stream.
json findAnswer(const std::string& body, int id) {
    if (body.rfind("{", 0) == 0)
        return parseJson(body);
    std::istringstream lines(body);
    for (std::string line; std::getline(lines, line);) {
        if (line.rfind("data:", 0) != 0)
            continue;
        const auto message = json::parse(line.substr(5), nullptr, false);
        if (message.is_object() && message.value("id", json()) == id)
            return message;
    }
    throw UserError("Music Generator hat leer geantwortet.");
}

std::string textOf(const json& result) {
    std::string text;
    for (const auto& part : result.value("content", json::array()))
        if (part.value("type", "") == "text")
            text += (text.empty() ? "" : "\n") + part.value("text", "");
    return text;
}

} // namespace

McpClient::McpClient(Connection connection) : connection_(std::move(connection)) {
    auto host = connection_.host;
    if (host.front() == '[')
        host = host.substr(1, host.size() - 2);
    http_ = std::make_unique<httplib::Client>(host, connection_.port);
    http_->set_connection_timeout(std::chrono::seconds(5));
    http_->set_keep_alive(true);
}

McpClient::~McpClient() = default;

void McpClient::abort() {
    aborted_ = true;
    http_->stop();
}

std::string McpClient::post(const json& body) {
    if (aborted_)
        throw UserError("Abgebrochen");
    httplib::Headers headers{{"Accept", "application/json, text/event-stream"},
                             {"Authorization", connection_.authorization}};
    if (!protocolVersion_.empty())
        headers.emplace("MCP-Protocol-Version", protocolVersion_);
    const auto response = http_->Post(connection_.path, headers, body.dump(), "application/json");
    if (!response)
        throw UserError("Music Generator antwortet nicht. Läuft die App und ist MCP aktiv?");
    if (response->status == 401 || response->status == 403)
        throw UserError("Zugang abgelehnt. Bitte die MCP-Konfiguration neu übernehmen.");
    if (response->status < 200 || response->status >= 300)
        throw UserError("Music Generator meldet HTTP-Fehler " + std::to_string(response->status) + ".");
    return response->body;
}

json McpClient::request(const std::string& method, json parameters) {
    const int id = nextId_++;
    const auto answer = findAnswer(
        post({{"jsonrpc", "2.0"}, {"id", id}, {"method", method}, {"params", std::move(parameters)}}), id);
    if (const auto error = answer.find("error"); error != answer.end())
        throw UserError(error->value("message", "Unbekannter MCP-Fehler"));
    return answer.value("result", json::object());
}

void McpClient::initialize() {
    if (!protocolVersion_.empty())
        return;
    const auto result = request("initialize",
                                {{"protocolVersion", kProtocolVersion},
                                 {"capabilities", json::object()},
                                 {"clientInfo", {{"name", "music-generator-daw-bridge"}, {"version", kVersion}}}});
    protocolVersion_ = result.value("protocolVersion", kProtocolVersion);
    post({{"jsonrpc", "2.0"}, {"method", "notifications/initialized"}});
}

json McpClient::callTool(const std::string& name, json arguments, std::chrono::seconds timeout) {
    http_->set_read_timeout(timeout);
    initialize();
    const auto result = request("tools/call", {{"name", name}, {"arguments", std::move(arguments)}});
    if (result.value("isError", false))
        throw UserError(textOf(result));
    const auto structured = result.find("structuredContent");
    if (structured == result.end() || !structured->is_object())
        return parseJson(textOf(result));
    return structured->contains("result") ? structured->at("result") : *structured;
}

} // namespace bridge
