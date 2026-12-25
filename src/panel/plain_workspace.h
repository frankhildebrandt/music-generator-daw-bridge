#pragma once

#include "panel/transport.h"
#include "panel/workspace.h"

#include <functional>

namespace bridge {

/// The panel of a normal effect without ARA: songs are dragged from the window into the timeline.
class PlainWorkspace : public Workspace {
public:
    PlainWorkspace(Folders folders, const Transport& transport, std::function<void()> changed)
        : session_(std::move(folders)), transport_(transport), changed_(std::move(changed)) {}

    Session& session() override { return session_; }
    HostView view() override;
    std::vector<TakeRow> takes() override;
    void poll() override;
    std::string report() override { return "Betriebsart: Effekt ohne ARA\n" + transport_.report(); }

    void setTrackName(std::string name) { track_ = std::move(name); }
    const std::vector<Take>& savedTakes() const { return takes_; }
    void restoreTakes(std::vector<Take> takes) { takes_ = std::move(takes); }

protected:
    Target target() override { return {}; }

private:
    Session session_;
    const Transport& transport_;
    std::function<void()> changed_;
    std::string track_;
    std::vector<Take> takes_;
};

} // namespace bridge
