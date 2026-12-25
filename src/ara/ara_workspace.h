#pragma once

#include "ara/bridge_document.h"
#include "ara/bridge_renderer.h"
#include "ara/bridge_view.h"
#include "panel/transport.h"
#include "panel/workspace.h"

namespace bridge {

/// The panel of a plug-in instance that is bound to clips through ARA.
class AraWorkspace : public Workspace {
public:
    /// Renderer and view may be missing, depending on the roles the DAW gave this instance.
    AraWorkspace(BridgeDocument& document, const BridgeRenderer* renderer, BridgeView* view,
                 const Transport& transport)
        : document_(document), renderer_(renderer), view_(view), transport_(transport) {}

    Session& session() override { return document_.session(); }
    HostView view() override;
    std::vector<TakeRow> takes() override;
    void poll() override { document_.collectFinished(); }
    std::string report() override;

    bool replacesClips() const override { return true; }
    void choose(int take) override;
    void nextClip() override { ++pick_; }
    bool needsClipChoice() override;

protected:
    Target target() override;

private:
    /// The part of a clip that a new song replaces, in song time.
    struct Span {
        const ARA::PlugIn::PlaybackRegion* region = nullptr;
        double start = 0;
        double end = 0;
    };

    Span span() const;
    const ARA::PlugIn::ViewSelection* selection() const;
    std::vector<ARA::PlugIn::PlaybackRegion*> ownRegions() const;

    BridgeDocument& document_;
    const BridgeRenderer* renderer_;
    BridgeView* view_;
    const Transport& transport_;
    size_t pick_ = 0;
};

} // namespace bridge
