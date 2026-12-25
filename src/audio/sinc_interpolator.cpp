#include "audio/sinc_interpolator.h"

#include <algorithm>
#include <cmath>

namespace bridge {
namespace {

constexpr int kPhases = 256;
constexpr int kZeroCrossings = 16;
constexpr double kPi = 3.14159265358979323846;

double sinc(double x) {
    return std::abs(x) < 1e-9 ? 1.0 : std::sin(kPi * x) / (kPi * x);
}

/// Blackman window over -1 to 1.
double window(double x) {
    return std::abs(x) >= 1.0 ? 0.0 : 0.42 + 0.5 * std::cos(kPi * x) + 0.08 * std::cos(2 * kPi * x);
}

} // namespace

SincInterpolator::SincInterpolator(double step) {
    const double cutoff = step > 1.0 ? 1.0 / step : 1.0;
    const int half = static_cast<int>(std::ceil(kZeroCrossings / cutoff));
    taps_ = 2 * half;
    table_.resize(static_cast<size_t>((kPhases + 1) * taps_));
    for (int phase = 0; phase <= kPhases; ++phase) {
        float* const row = table_.data() + phase * taps_;
        double sum = 0;
        for (int tap = 0; tap < taps_; ++tap) {
            const double distance = tap - (half - 1) - static_cast<double>(phase) / kPhases;
            const double weight = sinc(distance * cutoff) * window(distance / half);
            row[tap] = static_cast<float>(weight);
            sum += weight;
        }
        for (int tap = 0; tap < taps_; ++tap)
            row[tap] = static_cast<float>(row[tap] / sum);
    }
}

float SincInterpolator::at(const std::vector<float>& samples, double position) const noexcept {
    const double whole = std::floor(position);
    const double phase = (position - whole) * kPhases;
    const int row = static_cast<int>(phase);
    const auto blend = static_cast<float>(phase - row);
    const float* const low = table_.data() + row * taps_;
    const float* const high = low + taps_;

    const auto first = static_cast<int64_t>(whole) - (taps_ / 2 - 1);
    const auto count = static_cast<int64_t>(samples.size());
    const auto begin = std::max<int64_t>(0, -first);
    const auto end = std::min<int64_t>(taps_, count - first);
    float sum = 0;
    for (auto tap = begin; tap < end; ++tap)
        sum += samples[static_cast<size_t>(first + tap)] * (low[tap] + blend * (high[tap] - low[tap]));
    return sum;
}

} // namespace bridge
