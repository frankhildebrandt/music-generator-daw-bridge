#pragma once

#include "ara/loaded_take.h"

#include <ARA_Library/PlugIn/ARAPlug.h>

#include <nlohmann/json.hpp>

#include <vector>

namespace bridge {

/// The editable state of a clip: its takes and which of them sounds instead of the original.
class BridgeModification : public ARA::PlugIn::AudioModification {
public:
    BridgeModification(ARA::PlugIn::AudioSource* source, ARA::ARAAudioModificationHostRef host,
                       const ARA::PlugIn::AudioModification* original);

    const std::vector<std::shared_ptr<LoadedTake>>& takes() const { return takes_; }
    /// The take that should sound, or nothing for the original.
    std::shared_ptr<LoadedTake> activeTake() const;
    void add(Take take);
    void choose(int take);

    nlohmann::json save() const;
    void restore(const nlohmann::json& state);

private:
    std::vector<std::shared_ptr<LoadedTake>> takes_;
    int active_ = -1;
};

} // namespace bridge
