#pragma once

#include "ara/ara_workspace.h"

#include <TestHost.h>

#include <memory>

/// A small DAW project on the SDK's test host: one track with two clips of five seconds each.
class AraProject {
public:
    AraProject();
    ~AraProject();

    /// Tempo 120, then 60 from second 4 on, 3/4, A minor, and two chords.
    void shareMusic();
    void select(PlaybackRegion* region, const ARA::ARAContentTimeRange* range = nullptr);
    ARADocumentController& controller() { return *host_.getDocumentController(document_); }
    std::vector<float> render(int64_t position, int count, bool playing = true);

    PlaybackRegion* first = nullptr;
    PlaybackRegion* second = nullptr;
    AudioModification* modification = nullptr;
    Document* document() { return document_; }
    TestHost& host() { return host_; }
    bridge::AraWorkspace& workspace() { return *workspace_; }

private:
    TestHost host_;
    std::unique_ptr<PlugInEntry> entry_;
    SineAudioFile file_{"Aufnahme", 5.0, 48000.0, 2};
    Document* document_ = nullptr;
    MusicalContext* context_ = nullptr;
    const ARA::ARAPlugInExtensionInstance* instance_ = nullptr;
    std::unique_ptr<ARA::PlugIn::PlugInExtension> extension_;
    bridge::Transport transport_;
    std::unique_ptr<bridge::AraWorkspace> workspace_;
};
