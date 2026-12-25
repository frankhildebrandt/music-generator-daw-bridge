#include "panel/workspace.h"

#include <cstdlib>

namespace bridge {
namespace {

constexpr double kDefaultSeconds = 30;

std::string titleFor(const HostView& view) {
    if (!view.clip.empty())
        return view.clip;
    return view.track.empty() ? "DAW Bridge" : view.track;
}

} // namespace

double wantedSeconds(const Form& form, const HostView& view) {
    const double typed = std::atof(form.seconds.c_str());
    return typed > 0 ? typed : view.seconds.value_or(kDefaultSeconds);
}

void Workspace::generate(const Form& form) {
    const auto host = view();
    session().generate({form.prompt, form.style, titleFor(host), form.instrumental, wantedSeconds(form, host),
                        host.bpm, host.meter, host.appKey},
                       target());
}

} // namespace bridge
