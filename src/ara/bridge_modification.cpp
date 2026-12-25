#include "ara/bridge_modification.h"

namespace bridge {

/// A duplicated clip starts with the takes of the clip it came from.
BridgeModification::BridgeModification(ARA::PlugIn::AudioSource* source, ARA::ARAAudioModificationHostRef host,
                                       const ARA::PlugIn::AudioModification* original)
    : AudioModification(source, host, original) {
    if (const auto* const other = static_cast<const BridgeModification*>(original)) {
        takes_ = other->takes_;
        active_ = other->active_;
    }
}

std::shared_ptr<LoadedTake> BridgeModification::activeTake() const {
    return active_ < 0 ? nullptr : takes_[static_cast<size_t>(active_)];
}

void BridgeModification::add(Take take) {
    takes_.push_back(std::make_shared<LoadedTake>(std::move(take)));
    choose(static_cast<int>(takes_.size()) - 1);
}

void BridgeModification::choose(int take) {
    active_ = take >= 0 && take < static_cast<int>(takes_.size()) ? take : -1;
}

nlohmann::json BridgeModification::save() const {
    auto takes = nlohmann::json::array();
    for (const auto& take : takes_)
        takes.push_back(take->take());
    return {{"takes", takes}, {"active", active_}};
}

void BridgeModification::restore(const nlohmann::json& state) {
    takes_.clear();
    for (const auto& take : state.value("takes", nlohmann::json::array()))
        takes_.push_back(std::make_shared<LoadedTake>(take.get<Take>()));
    choose(state.value("active", -1));
}

} // namespace bridge
