#pragma once

#include "app/session.h"
#include "ara/bridge_modification.h"

#include <ARA_Library/PlugIn/ARAPlug.h>

namespace bridge {

/// The ARA side of the bridge: owns the clips' takes and the connection shared by all windows of a project.
class BridgeDocument : public ARA::PlugIn::DocumentController {
public:
    BridgeDocument(const ARA::PlugIn::PlugInEntry* entry, const ARA::ARADocumentControllerHostInstance* host);

    Session& session() { return session_; }
    /// Songs that belong to no clip, because none was selected or it is gone.
    const std::vector<Take>& looseTakes() const { return loose_; }

    /// Hand finished songs to their clips, unless the DAW is just editing the project.
    void collectFinished() noexcept;
    void choose(BridgeModification& modification, int take);

protected:
    void willNotifyModelUpdates() noexcept override { collectFinished(); }
    void didEndEditing() noexcept override;

    bool doRestoreObjectsFromArchive(ARA::PlugIn::HostArchiveReader* reader,
                                     const ARA::PlugIn::RestoreObjectsFilter* filter) noexcept override;
    bool doStoreObjectsToArchive(ARA::PlugIn::HostArchiveWriter* writer,
                                 const ARA::PlugIn::StoreObjectsFilter* filter) noexcept override;

    ARA::PlugIn::Document* doCreateDocument() noexcept override;
    void doDestroyDocument(ARA::PlugIn::Document* document) noexcept override { delete document; }

    ARA::PlugIn::MusicalContext* doCreateMusicalContext(ARA::PlugIn::Document* document,
                                                        ARA::ARAMusicalContextHostRef host) noexcept override;
    void doDestroyMusicalContext(ARA::PlugIn::MusicalContext* context) noexcept override { delete context; }
    /// Nothing is cached, so the panel sees new musical content by itself.
    void doUpdateMusicalContextContent(ARA::PlugIn::MusicalContext*, const ARA::ARAContentTimeRange*,
                                       ARA::ContentUpdateScopes) noexcept override {}

    ARA::PlugIn::RegionSequence* doCreateRegionSequence(ARA::PlugIn::Document* document,
                                                        ARA::ARARegionSequenceHostRef host) noexcept override;
    void doDestroyRegionSequence(ARA::PlugIn::RegionSequence* sequence) noexcept override { delete sequence; }

    ARA::PlugIn::AudioSource* doCreateAudioSource(ARA::PlugIn::Document* document,
                                                  ARA::ARAAudioSourceHostRef host) noexcept override;
    void doDestroyAudioSource(ARA::PlugIn::AudioSource* source) noexcept override { delete source; }
    void willUpdateAudioSourceProperties(
        ARA::PlugIn::AudioSource* source,
        ARA::PlugIn::PropertiesPtr<ARA::ARAAudioSourceProperties> properties) noexcept override;
    void doUpdateAudioSourceContent(ARA::PlugIn::AudioSource* source, const ARA::ARAContentTimeRange* range,
                                    ARA::ContentUpdateScopes scopes) noexcept override;
    void willEnableAudioSourceSamplesAccess(ARA::PlugIn::AudioSource*, bool) noexcept override {}
    void didEnableAudioSourceSamplesAccess(ARA::PlugIn::AudioSource* source, bool enable) noexcept override;

    ARA::PlugIn::AudioModification* doCreateAudioModification(
        ARA::PlugIn::AudioSource* source, ARA::ARAAudioModificationHostRef host,
        const ARA::PlugIn::AudioModification* original) noexcept override;
    void doDestroyAudioModification(ARA::PlugIn::AudioModification* modification) noexcept override {
        delete modification;
    }
    bool doIsAudioModificationPreservingAudioSourceSignal(
        ARA::PlugIn::AudioModification* modification) noexcept override;

    ARA::PlugIn::PlaybackRegion* doCreatePlaybackRegion(ARA::PlugIn::AudioModification* modification,
                                                        ARA::ARAPlaybackRegionHostRef host) noexcept override;
    void doDestroyPlaybackRegion(ARA::PlugIn::PlaybackRegion* region) noexcept override { delete region; }

    ARA::PlugIn::PlaybackRenderer* doCreatePlaybackRenderer() noexcept override;
    void doDestroyPlaybackRenderer(ARA::PlugIn::PlaybackRenderer* renderer) noexcept override { delete renderer; }
    ARA::PlugIn::EditorRenderer* doCreateEditorRenderer() noexcept override;
    void doDestroyEditorRenderer(ARA::PlugIn::EditorRenderer* renderer) noexcept override { delete renderer; }
    ARA::PlugIn::EditorView* doCreateEditorView() noexcept override;
    void doDestroyEditorView(ARA::PlugIn::EditorView* view) noexcept override { delete view; }

private:
    BridgeModification* findModification(const std::string& persistentId) const;
    void soundChanged(BridgeModification& modification);
    void rebuildRenderers();

    Session session_;
    std::vector<Take> loose_;
};

/// The entry point that hosts find through the VST3 factory.
const ARA::ARAFactory* araFactory();

} // namespace bridge
