#include "DSP/GraintableEngine/GraintableLibrary.h"
#include "Utilities/DSPMath.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>

namespace graintable::dsp
{

namespace
{

template <typename Fn>
Graintable makeTable(const std::string& id,
                     const std::string& name,
                     GraintableCategory category,
                     MotionPattern pattern,
                     float defaultRate,
                     std::size_t numGrains,
                     Fn&& generator,
                     bool normalizePerGrain = true)
{
    Graintable table;
    table.id = id;
    table.name = name;
    table.category = category;
    table.motionPattern = pattern;
    table.defaultMotionRateGrainsPerSec = defaultRate;
    table.grains.resize(numGrains);

    std::vector<std::array<float, Grain::kLength>> rawGrains(numGrains);
    float globalPeak = 1e-6f;

    for (std::size_t g = 0; g < numGrains; ++g)
    {
        const double u = (numGrains > 1)
            ? static_cast<double>(g) / static_cast<double>(numGrains - 1)
            : 0.0;

        for (std::size_t i = 0; i < Grain::kLength; ++i)
        {
            const double phase = static_cast<double>(i) / static_cast<double>(Grain::kLength);
            const float val = static_cast<float>(generator(u, phase, g, i));
            rawGrains[g][i] = val;
            globalPeak = std::max(globalPeak, std::abs(val));
        }
    }

    const float globalScale = normalizePerGrain ? 1.0f : (1.0f / globalPeak);
    for (std::size_t g = 0; g < numGrains; ++g)
    {
        if (!normalizePerGrain)
        {
            for (float& s : rawGrains[g])
                s *= globalScale;
        }
        table.grains[g].buildFromSamples(rawGrains[g], true, normalizePerGrain);
    }

    return table;
}

double deterministicHash(std::uint64_t seed) noexcept
{
    seed ^= seed >> 33;
    seed *= 0xff51afd7ed558ccdULL;
    seed ^= seed >> 33;
    seed *= 0xc4ceb9fe1a85ec53ULL;
    seed ^= seed >> 33;
    return static_cast<double>(seed & 0xFFFFFFULL) / static_cast<double>(0xFFFFFFULL) * 2.0 - 1.0;
}

} // namespace

GraintableLibrary::GraintableLibrary()
{
    buildFactoryLibrary();
}

const Graintable& GraintableLibrary::getTable(std::size_t index) const noexcept
{
    if (tables_.empty())
    {
        static const Graintable empty;
        return empty;
    }
    return tables_[std::min(index, tables_.size() - 1)];
}

int GraintableLibrary::findTableIndexById(const std::string& id) const noexcept
{
    for (std::size_t i = 0; i < tables_.size(); ++i)
    {
        if (tables_[i].id == id)
            return static_cast<int>(i);
    }
    return 0;
}

std::vector<std::string> GraintableLibrary::getDisplayNames() const
{
    std::vector<std::string> names;
    names.reserve(tables_.size());
    for (const auto& t : tables_)
        names.push_back(std::string(categoryToString(t.category)) + ": " + t.name);
    return names;
}

void GraintableLibrary::buildFactoryLibrary()
{
    tables_.clear();
    tables_.reserve(36);

    // 1. Analog: Warm Saw Sweep (48 grains, ForwardBackward)
    tables_.push_back(makeTable(
        "analog_warm_saw_sweep", "Warm Saw Sweep",
        GraintableCategory::Analog, MotionPattern::ForwardBackward, 10.0f, 48,
        [](double u, double p, std::size_t, std::size_t)
        {
            const int maxHarm = 2 + static_cast<int>(u * 42.0);
            const double resCenter = 2.0 + u * 28.0;
            double sum = 0.0;
            for (int h = 1; h <= maxHarm; ++h)
            {
                const double baseAmp = 1.0 / static_cast<double>(h);
                const double dist = (static_cast<double>(h) - resCenter) / (2.5 + u * 3.0);
                const double resGain = 1.0 + 1.8 * std::exp(-dist * dist);
                sum += baseAmp * resGain * std::sin(kTwoPi * static_cast<double>(h) * p);
            }
            return std::tanh(sum * 0.75);
        }));

    // 2. Analog: Pulse Width Morph (48 grains, ForwardBackward)
    tables_.push_back(makeTable(
        "analog_pwm_morph", "Pulse Width Morph",
        GraintableCategory::Analog, MotionPattern::ForwardBackward, 9.0f, 48,
        [](double u, double p, std::size_t, std::size_t)
        {
            const double duty = 0.50 - 0.44 * u;
            double sum = 0.0;
            for (int h = 1; h <= 48; ++h)
            {
                const double coeff = std::sin(kPi * static_cast<double>(h) * duty)
                                   / (kPi * static_cast<double>(h));
                const double rolloff = std::cos(0.5 * kPi * static_cast<double>(h) / 49.0);
                sum += coeff * rolloff * std::cos(kTwoPi * static_cast<double>(h) * (p - 0.5 * duty));
            }
            return sum * 2.2;
        }));

    // 3. Digital: Harmonic Prism (48 grains, Forward)
    tables_.push_back(makeTable(
        "digital_harmonic_prism", "Harmonic Prism",
        GraintableCategory::Digital, MotionPattern::Forward, 14.0f, 48,
        [](double u, double p, std::size_t, std::size_t)
        {
            double sum = std::sin(kTwoPi * p) * 0.6;
            const double sweep = 1.0 + u * 16.0;
            for (int h = 2; h <= 32; ++h)
            {
                const double primeWeight = ((h % 2 != 0) || (h % 3 == 0)) ? 1.0 : 0.35;
                const double env = std::exp(-std::pow((static_cast<double>(h) - sweep) / 3.2, 2.0));
                sum += primeWeight * env * 0.55 * std::sin(kTwoPi * static_cast<double>(h) * p + u * h * 0.4);
            }
            return sum;
        }));

    // 4. Digital: Phase Distort Bell (48 grains, ForwardBackward)
    tables_.push_back(makeTable(
        "digital_pd_bell", "Phase Distort Bell",
        GraintableCategory::Digital, MotionPattern::ForwardBackward, 11.0f, 48,
        [](double u, double p, std::size_t, std::size_t)
        {
            const double pdAmount = 0.05 + 0.85 * u;
            const double warped = p + pdAmount * 0.25 * std::sin(kTwoPi * 2.0 * p);
            const double carrier = std::sin(kTwoPi * warped);
            const double overtone = 0.45 * u * std::sin(kTwoPi * 3.0 * warped + 0.5 * std::sin(kTwoPi * 4.0 * p));
            return carrier + overtone;
        }));

    // 5. Metallic: FM Inharmonic Choir (48 grains, ForwardBackward)
    tables_.push_back(makeTable(
        "metallic_fm_choir", "FM Inharmonic Choir",
        GraintableCategory::Metallic, MotionPattern::ForwardBackward, 10.0f, 48,
        [](double u, double p, std::size_t, std::size_t)
        {
            const double index = 0.3 + 4.2 * u;
            const double mod1 = std::sin(kTwoPi * 3.0 * p + u * 2.0);
            const double mod2 = 0.5 * std::sin(kTwoPi * 7.0 * p);
            const double sig = std::sin(kTwoPi * p + index * (0.7 * mod1 + 0.3 * mod2));
            const double clang = 0.35 * std::sin(kTwoPi * 5.0 * p + index * 0.6 * mod2);
            return sig + clang;
        }));

    // 6. Metallic: Resonant Plate (48 grains, Forward)
    tables_.push_back(makeTable(
        "metallic_resonant_plate", "Resonant Plate",
        GraintableCategory::Metallic, MotionPattern::Forward, 13.0f, 48,
        [](double u, double p, std::size_t, std::size_t)
        {
            static constexpr std::array<int, 8> modes = {1, 3, 5, 8, 11, 15, 19, 24};
            double sum = 0.0;
            for (std::size_t m = 0; m < modes.size(); ++m)
            {
                const double phaseOffset = kTwoPi * u * static_cast<double>(m + 1) * 0.75;
                const double amp = (1.0 / (1.0 + 0.45 * static_cast<double>(m)))
                                 * (0.4 + 0.6 * std::sin(kPi * (u + static_cast<double>(m) * 0.17)));
                sum += amp * std::sin(kTwoPi * static_cast<double>(modes[m]) * p + phaseOffset);
            }
            return sum;
        }));

    // 7. Organic: Bowed String Evolution (48 grains, ForwardBackward)
    tables_.push_back(makeTable(
        "organic_bowed_string", "Bowed String Evolution",
        GraintableCategory::Organic, MotionPattern::ForwardBackward, 8.0f, 48,
        [](double u, double p, std::size_t, std::size_t)
        {
            double sum = 0.0;
            const double bowPressure = 0.3 + 0.7 * u;
            for (int h = 1; h <= 28; ++h)
            {
                const double bodyFormant = 1.0 + 0.9 * std::exp(-std::pow((h - 4.0) / 1.8, 2.0))
                                               + 0.7 * std::exp(-std::pow((h - (9.0 + 6.0 * u)) / 2.5, 2.0));
                const double amp = bodyFormant / std::pow(static_cast<double>(h), 1.35 - 0.35 * bowPressure);
                sum += amp * std::sin(kTwoPi * static_cast<double>(h) * p + 0.15 * h * u);
            }
            return sum;
        }));

    // 8. Organic: Breath & Reed (48 grains, ForwardBackward)
    tables_.push_back(makeTable(
        "organic_breath_reed", "Breath & Reed",
        GraintableCategory::Organic, MotionPattern::ForwardBackward, 10.0f, 48,
        [](double u, double p, std::size_t g, std::size_t i)
        {
            double sum = 0.0;
            for (int h = 1; h <= 25; ++h)
            {
                const bool isOdd = (h % 2 != 0);
                const double evenMix = u * 0.65;
                const double weight = isOdd ? 1.0 : evenMix;
                const double amp = weight / std::pow(static_cast<double>(h), 1.15);
                sum += amp * std::sin(kTwoPi * static_cast<double>(h) * p);
            }
            const double breath = 0.18 * (1.0 - 0.6 * u)
                                * deterministicHash(static_cast<std::uint64_t>(g * 2048 + i + 777));
            return sum + breath * std::sin(kTwoPi * 7.0 * p);
        }));

    // 9. Vocal-like: Vowel Morph A-E-I-O-U (64 grains, ForwardBackward)
    tables_.push_back(makeTable(
        "vocal_vowel_morph", "Vowel Morph A-E-I-O-U",
        GraintableCategory::VocalLike, MotionPattern::ForwardBackward, 11.0f, 64,
        [](double u, double p, std::size_t, std::size_t)
        {
            // Formants expressed as harmonic positions relative to ~130 Hz fundamental
            struct Vowel { double f1, f2, f3; };
            static constexpr std::array<Vowel, 5> vowels {{
                { 5.6,  9.2, 19.5 }, // /a/
                { 3.8, 14.5, 20.5 }, // /e/
                { 2.3, 17.8, 23.0 }, // /i/
                { 3.6,  6.5, 18.5 }, // /o/
                { 2.5,  5.8, 17.5 }  // /u/
            }};

            const double scaled = u * static_cast<double>(vowels.size() - 1);
            const auto idx = std::min<std::size_t>(static_cast<std::size_t>(scaled), vowels.size() - 2);
            const double frac = scaled - static_cast<double>(idx);

            const double f1 = vowels[idx].f1 + frac * (vowels[idx + 1].f1 - vowels[idx].f1);
            const double f2 = vowels[idx].f2 + frac * (vowels[idx + 1].f2 - vowels[idx].f2);
            const double f3 = vowels[idx].f3 + frac * (vowels[idx + 1].f3 - vowels[idx].f3);

            double sum = 0.0;
            for (int h = 1; h <= 30; ++h)
            {
                const double hf = static_cast<double>(h);
                const double g1 = std::exp(-std::pow((hf - f1) / 1.4, 2.0));
                const double g2 = 0.75 * std::exp(-std::pow((hf - f2) / 1.9, 2.0));
                const double g3 = 0.45 * std::exp(-std::pow((hf - f3) / 2.2, 2.0));
                const double glottal = 1.0 / (1.0 + 0.15 * hf);
                const double amp = glottal * (0.08 + g1 + g2 + g3);
                sum += amp * std::sin(kTwoPi * hf * p);
            }
            return sum;
        }));

    // 10. Vocal-like: Choir Formant Pad (48 grains, ForwardBackward)
    tables_.push_back(makeTable(
        "vocal_choir_pad", "Choir Formant Pad",
        GraintableCategory::VocalLike, MotionPattern::ForwardBackward, 7.5f, 48,
        [](double u, double p, std::size_t, std::size_t)
        {
            const double f1 = 3.2 + 2.4 * std::sin(kPi * u);
            const double f2 = 8.0 + 7.5 * u;
            double sum = 0.0;
            for (int h = 1; h <= 28; ++h)
            {
                const double hf = static_cast<double>(h);
                const double peak = std::exp(-std::pow((hf - f1) / 1.8, 2.0))
                                  + 0.7 * std::exp(-std::pow((hf - f2) / 2.4, 2.0));
                const double chorusPhase = 0.4 * std::sin(kTwoPi * u * 2.0 + hf * 0.35);
                sum += (0.12 + peak) / std::sqrt(hf) * std::sin(kTwoPi * hf * p + chorusPhase);
            }
            return sum;
        }));

    // 11. Noise: Filtered Pink Grain (48 grains, Forward)
    tables_.push_back(makeTable(
        "noise_filtered_pink", "Filtered Pink Grain",
        GraintableCategory::Noise, MotionPattern::Forward, 18.0f, 48,
        [](double u, double p, std::size_t g, std::size_t)
        {
            const double center = 4.0 + u * 36.0;
            double sum = 0.25 * std::sin(kTwoPi * p);
            for (int h = 2; h <= 48; ++h)
            {
                const double hf = static_cast<double>(h);
                const double bp = std::exp(-std::pow((hf - center) / (3.0 + u * 5.0), 2.0));
                const double rndAmp = 0.5 + 0.5 * deterministicHash(static_cast<std::uint64_t>(g * 131 + h * 17));
                const double rndPhase = kPi * deterministicHash(static_cast<std::uint64_t>(g * 977 + h * 53));
                sum += (0.15 / std::sqrt(hf) + 0.75 * bp) * rndAmp * std::sin(kTwoPi * hf * p + rndPhase);
            }
            return sum;
        }));

    // 12. Noise: Crackle & Air (48 grains, Forward)
    tables_.push_back(makeTable(
        "noise_crackle_air", "Crackle & Air",
        GraintableCategory::Noise, MotionPattern::Forward, 22.0f, 48,
        [](double u, double p, std::size_t g, std::size_t i)
        {
            const double n = deterministicHash(static_cast<std::uint64_t>(g * 4096 + i * 31 + 19));
            const double tonal = (0.6 - 0.4 * u) * std::sin(kTwoPi * p + 0.3 * std::sin(kTwoPi * 3.0 * p));
            const double air = (0.25 + 0.65 * u) * n * (0.5 - 0.5 * std::cos(kTwoPi * p));
            return tonal + air;
        }));

    // 13. Textures: Shimmering Glass (64 grains, ForwardBackward)
    tables_.push_back(makeTable(
        "textures_shimmering_glass", "Shimmering Glass",
        GraintableCategory::Textures, MotionPattern::ForwardBackward, 9.0f, 64,
        [](double u, double p, std::size_t, std::size_t)
        {
            double sum = 0.35 * std::sin(kTwoPi * p);
            for (int h = 2; h <= 40; ++h)
            {
                const double hf = static_cast<double>(h);
                const double shimmer = 0.5 + 0.5 * std::sin(kTwoPi * (u * 2.5 + hf * 0.23));
                const double band = std::exp(-std::pow((hf - (6.0 + 22.0 * u)) / 6.0, 2.0));
                sum += (shimmer * band * 0.6 + 0.15 / hf) * std::sin(kTwoPi * hf * p + u * hf * 0.5);
            }
            return sum;
        }));

    // 14. Textures: Deep Drone Drift (48 grains, ForwardBackward)
    tables_.push_back(makeTable(
        "textures_deep_drone", "Deep Drone Drift",
        GraintableCategory::Textures, MotionPattern::ForwardBackward, 6.0f, 48,
        [](double u, double p, std::size_t, std::size_t)
        {
            const double drift = kTwoPi * u;
            const double sub = std::sin(kTwoPi * p);
            const double fifth = 0.45 * std::sin(kTwoPi * 3.0 * p + drift);
            const double oct = 0.55 * std::sin(kTwoPi * 2.0 * p - drift * 0.5);
            const double cluster = 0.35 * std::sin(kTwoPi * 4.0 * p + 1.5 * drift)
                                 + 0.25 * std::sin(kTwoPi * 6.0 * p - 2.0 * drift);
            return sub + oct + fifth + cluster;
        }));

    // 15. Experimental: Chaos Fold (48 grains, Forward)
    tables_.push_back(makeTable(
        "experimental_chaos_fold", "Chaos Fold",
        GraintableCategory::Experimental, MotionPattern::Forward, 15.0f, 48,
        [](double u, double p, std::size_t, std::size_t)
        {
            const double drive = 1.0 + u * 6.5;
            const double base = std::sin(kTwoPi * p) + 0.35 * std::sin(kTwoPi * 2.0 * p + u * kPi);
            return std::sin(drive * base);
        }));

    // 16. Experimental: Spectral Alien (48 grains, ForwardBackward)
    tables_.push_back(makeTable(
        "experimental_spectral_alien", "Spectral Alien",
        GraintableCategory::Experimental, MotionPattern::ForwardBackward, 12.0f, 48,
        [](double u, double p, std::size_t, std::size_t)
        {
            double sum = 0.0;
            for (int h = 1; h <= 36; ++h)
            {
                const double hf = static_cast<double>(h);
                const double comb = 0.5 + 0.5 * std::cos(kTwoPi * (hf * (0.12 + 0.25 * u)));
                const double sweep = std::exp(-std::pow((hf - (32.0 - 28.0 * u)) / 4.5, 2.0));
                sum += (comb * sweep + 0.1 / hf) * std::sin(kTwoPi * hf * p + std::sin(kTwoPi * u * 3.0) * hf * 0.2);
            }
            return sum;
        }));

    // 17. Analog: Square*4 (48 grains, ForwardBackward) - 4x unison phase-drifting square ensemble
    tables_.push_back(makeTable(
        "analog_square_x4", "Square*4",
        GraintableCategory::Analog, MotionPattern::ForwardBackward, 70.0f, 48,
        [](double u, double p, std::size_t, std::size_t)
        {
            static constexpr std::array<double, 4> kDriftSpread = { -0.750, -0.250, 0.250, 0.750 };
            double sum = 0.0;
            for (int v = 0; v < 4; ++v)
            {
                const double vp = p + kDriftSpread[static_cast<std::size_t>(v)] * u;
                // Warm fundamental H1 reinforcement + full odd-harmonic 1/h square tail up to Grain mipmap limit
                sum += 3.10 * std::sin(kTwoPi * vp);
                for (int h = 3; h <= 95; h += 2)
                    sum += (1.0 / static_cast<double>(h)) * std::sin(kTwoPi * static_cast<double>(h) * vp);
            }
            return sum;
        },
        false));

    // 18. Analog: Sawtooth*4 (48 grains, ForwardBackward) - 4x unison saw ensemble
    tables_.push_back(makeTable(
        "analog_sawtooth_x4", "Sawtooth*4",
        GraintableCategory::Analog, MotionPattern::ForwardBackward, 68.0f, 48,
        [](double u, double p, std::size_t, std::size_t)
        {
            static constexpr std::array<double, 4> kInit  = { -0.020, -0.006, 0.006, 0.020 };
            static constexpr std::array<double, 4> kDrift = { -0.750, -0.250, 0.250, 0.750 };
            double sum = 0.0;
            for (int v = 0; v < 4; ++v)
            {
                const double vp = p + kInit[static_cast<std::size_t>(v)]
                                    + kDrift[static_cast<std::size_t>(v)] * u;
                for (int h = 1; h <= 64; ++h)
                {
                    const double roll = std::cos(0.5 * kPi * static_cast<double>(h) / 66.0);
                    sum += (roll / static_cast<double>(h)) * std::sin(kTwoPi * static_cast<double>(h) * vp);
                }
            }
            return sum;
        },
        false));

    // 19. Analog: Sine (32 grains, ForwardBackward) - Pure sine to warm tube harmonics
    tables_.push_back(makeTable(
        "analog_sine", "Sine",
        GraintableCategory::Analog, MotionPattern::ForwardBackward, 8.0f, 32,
        [](double u, double p, std::size_t, std::size_t)
        {
            const double fund = std::sin(kTwoPi * p);
            const double warm = 0.22 * u * std::sin(kTwoPi * 2.0 * p)
                              + 0.14 * u * u * std::sin(kTwoPi * 3.0 * p);
            return fund + warm;
        }));

    // 20. Analog: Triangle (48 grains, ForwardBackward) - Pure triangle to wavefolded shimmer
    tables_.push_back(makeTable(
        "analog_triangle", "Triangle",
        GraintableCategory::Analog, MotionPattern::ForwardBackward, 9.5f, 48,
        [](double u, double p, std::size_t, std::size_t)
        {
            double tri = 0.0;
            for (int k = 0; k < 15; ++k)
            {
                const int h = 2 * k + 1;
                const double sign = (k % 2 == 0) ? 1.0 : -1.0;
                tri += (sign / static_cast<double>(h * h)) * std::sin(kTwoPi * static_cast<double>(h) * p);
            }
            const double fold = std::sin((1.0 + 3.2 * u) * tri);
            return (1.0 - 0.55 * u) * tri + 0.55 * u * fold;
        }));

    // 21. Analog: Pulse*4 (48 grains, ForwardBackward) - 4x unison PWM pulse cluster
    tables_.push_back(makeTable(
        "analog_pulse_x4", "Pulse*4",
        GraintableCategory::Analog, MotionPattern::ForwardBackward, 11.5f, 48,
        [](double u, double p, std::size_t, std::size_t)
        {
            static constexpr std::array<double, 4> kPhase = { 0.0, 0.23, 0.51, 0.77 };
            const double duty = 0.44 - 0.36 * u;
            double sum = 0.0;
            for (int v = 0; v < 4; ++v)
            {
                const double vp = p + kPhase[static_cast<std::size_t>(v)] * (0.3 + 0.9 * u);
                for (int h = 1; h <= 36; ++h)
                {
                    const double coeff = std::sin(kPi * static_cast<double>(h) * duty)
                                       / (kPi * static_cast<double>(h));
                    sum += coeff * std::cos(kTwoPi * static_cast<double>(h) * (vp - 0.5 * duty));
                }
            }
            return std::tanh(sum * 0.72);
        }));

    // 22. Analog: Sub Bass (32 grains, ForwardBackward) - Deep fundamental + sub-punch harmonics
    tables_.push_back(makeTable(
        "analog_sub_bass", "Sub Bass",
        GraintableCategory::Analog, MotionPattern::ForwardBackward, 7.0f, 32,
        [](double u, double p, std::size_t, std::size_t)
        {
            const double sub = std::sin(kTwoPi * p);
            const double h2  = (0.18 + 0.35 * u) * std::sin(kTwoPi * 2.0 * p);
            const double h3  = (0.08 + 0.28 * u) * std::sin(kTwoPi * 3.0 * p);
            const double h5  = 0.12 * u * u * std::sin(kTwoPi * 5.0 * p);
            return std::tanh((sub + h2 + h3 + h5) * (1.0 + 0.6 * u));
        }));

    // 23. Digital: Hard Sync (48 grains, ForwardBackward) - Classic synced slave ratio sweep
    tables_.push_back(makeTable(
        "digital_hard_sync", "Hard Sync",
        GraintableCategory::Digital, MotionPattern::ForwardBackward, 13.0f, 48,
        [](double u, double p, std::size_t, std::size_t)
        {
            const double ratio = 1.0 + u * 5.5;
            const double slavePhase = p * ratio;
            const double slaveSig = 0.75 * std::sin(kTwoPi * slavePhase)
                                  + 0.25 * std::sin(kTwoPi * 2.0 * slavePhase);
            // Raised-cosine window at master wrap boundary to guarantee discontinuity-free periodic grains
            const double edgeDist = std::min(p, 1.0 - p);
            const double window = (edgeDist < 0.04) ? 0.5 * (1.0 - std::cos(kPi * edgeDist / 0.04)) : 1.0;
            return slaveSig * window + 0.22 * std::sin(kTwoPi * p);
        }));

    // 24. Digital: Supersaw Sweep (48 grains, ForwardBackward) - 7-voice detuned saw cluster
    tables_.push_back(makeTable(
        "digital_supersaw_sweep", "Supersaw Sweep",
        GraintableCategory::Digital, MotionPattern::ForwardBackward, 12.0f, 48,
        [](double u, double p, std::size_t, std::size_t)
        {
            static constexpr std::array<double, 7> kDetune = { -0.51, -0.34, -0.17, 0.0, 0.19, 0.36, 0.53 };
            double sum = 0.0;
            for (int v = 0; v < 7; ++v)
            {
                const double weight = (v == 3) ? 1.2 : 0.78;
                const double vp = p + kDetune[static_cast<std::size_t>(v)] * (0.25 + 1.6 * u);
                for (int h = 1; h <= 28; ++h)
                    sum += (weight / static_cast<double>(h)) * std::sin(kTwoPi * static_cast<double>(h) * vp);
            }
            return std::tanh(sum * 0.22);
        }));

    // 25. Digital: Organ*4 (48 grains, ForwardBackward) - Drawbar additive organ ensemble
    tables_.push_back(makeTable(
        "digital_organ_x4", "Organ*4",
        GraintableCategory::Digital, MotionPattern::ForwardBackward, 9.0f, 48,
        [](double u, double p, std::size_t, std::size_t)
        {
            static constexpr std::array<int, 9> kBars = { 1, 2, 3, 4, 6, 8, 10, 12, 16 };
            double sum = 0.0;
            for (std::size_t b = 0; b < kBars.size(); ++b)
            {
                const double pos = static_cast<double>(b) / static_cast<double>(kBars.size() - 1);
                const double amp = 0.25 + 0.75 * std::exp(-std::pow((pos - u) / 0.32, 2.0));
                const double chorus = 0.35 * std::sin(kTwoPi * (u * 2.0 + pos));
                sum += amp * std::sin(kTwoPi * static_cast<double>(kBars[b]) * p + chorus);
            }
            return sum * 0.24;
        }));

    // 26. Digital: FM Lead (48 grains, ForwardBackward) - Expressive FM synth lead sweep
    tables_.push_back(makeTable(
        "digital_fm_lead", "FM Lead",
        GraintableCategory::Digital, MotionPattern::ForwardBackward, 12.5f, 48,
        [](double u, double p, std::size_t, std::size_t)
        {
            const double idx = 0.25 + 3.4 * u;
            const double mod = std::sin(kTwoPi * 2.0 * p) + 0.35 * std::sin(kTwoPi * 3.0 * p + u * kPi);
            return std::sin(kTwoPi * p + idx * mod) + 0.2 * std::sin(kTwoPi * 2.0 * p);
        }));

    // 27. Metallic: Synth Brass (48 grains, ForwardBackward) - Punchy FM brass harmonic swell
    tables_.push_back(makeTable(
        "metallic_synth_brass", "Synth Brass",
        GraintableCategory::Metallic, MotionPattern::ForwardBackward, 10.0f, 48,
        [](double u, double p, std::size_t, std::size_t)
        {
            const double cutoffH = 4.0 + 24.0 * u;
            double sum = 0.0;
            for (int h = 1; h <= 30; ++h)
            {
                const double hf = static_cast<double>(h);
                const double lp = 1.0 / (1.0 + std::pow(hf / cutoffH, 3.0));
                const double bite = 1.0 + 0.8 * std::exp(-std::pow((hf - cutoffH * 0.75) / 2.5, 2.0));
                sum += (lp * bite / std::pow(hf, 0.85)) * std::sin(kTwoPi * hf * p);
            }
            return std::tanh(sum * 0.7);
        }));

    // 28. Metallic: Crystal Chime (48 grains, Forward) - Shimmering high-partial chimes
    tables_.push_back(makeTable(
        "metallic_crystal_chime", "Crystal Chime",
        GraintableCategory::Metallic, MotionPattern::Forward, 14.0f, 48,
        [](double u, double p, std::size_t, std::size_t)
        {
            static constexpr std::array<int, 7> kPartials = { 1, 2, 4, 7, 11, 14, 19 };
            double sum = 0.45 * std::sin(kTwoPi * p);
            for (std::size_t k = 1; k < kPartials.size(); ++k)
            {
                const double pos = static_cast<double>(k) / static_cast<double>(kPartials.size() - 1);
                const double env = std::exp(-std::pow((pos - u) / 0.35, 2.0));
                sum += (0.42 * env + 0.06) * std::sin(kTwoPi * static_cast<double>(kPartials[k]) * p + u * k * 1.1);
            }
            return sum;
        }));

    // 29. Organic: Pluck Harp (48 grains, Forward) - Bright plucked string decay grain sweep
    tables_.push_back(makeTable(
        "organic_pluck_harp", "Pluck Harp",
        GraintableCategory::Organic, MotionPattern::Forward, 16.0f, 48,
        [](double u, double p, std::size_t, std::size_t)
        {
            const double damping = 0.85 + 2.2 * u;
            double sum = 0.0;
            for (int h = 1; h <= 28; ++h)
            {
                const double hf = static_cast<double>(h);
                const double amp = std::pow(1.0 / hf, damping) * (1.0 - 0.12 * std::sin(kPi * hf * 0.17));
                sum += amp * std::sin(kTwoPi * hf * p);
            }
            return sum * 0.85;
        }));

    // 30. Organic: Warm Strings (48 grains, ForwardBackward) - Ensemble string choir shimmer
    tables_.push_back(makeTable(
        "organic_warm_strings", "Warm Strings",
        GraintableCategory::Organic, MotionPattern::ForwardBackward, 7.5f, 48,
        [](double u, double p, std::size_t, std::size_t)
        {
            double sum = 0.0;
            for (int h = 1; h <= 26; ++h)
            {
                const double hf = static_cast<double>(h);
                const double f1 = 1.0 + 0.8 * std::exp(-std::pow((hf - 3.0) / 1.5, 2.0));
                const double f2 = 0.65 * std::exp(-std::pow((hf - (8.0 + 6.0 * u)) / 2.8, 2.0));
                const double phase = 0.5 * std::sin(kTwoPi * (u + hf * 0.13));
                sum += ((f1 + f2) / std::pow(hf, 1.15)) * std::sin(kTwoPi * hf * p + phase);
            }
            return std::tanh(sum * 0.65);
        }));

    // 31. Analog: Square (32 grains, ForwardBackward) - Classic hollow odd-harmonic square morph
    tables_.push_back(makeTable(
        "analog_square", "Square",
        GraintableCategory::Analog, MotionPattern::ForwardBackward, 9.0f, 32,
        [](double u, double p, std::size_t, std::size_t)
        {
            const int maxHarm = 9 + static_cast<int>(u * 30.0);
            double sum = 0.0;
            for (int h = 1; h <= maxHarm; h += 2)
                sum += (1.0 / static_cast<double>(h)) * std::sin(kTwoPi * static_cast<double>(h) * p);
            return std::tanh(sum * 1.15);
        }));

    // 32. Analog: Square*16 (48 grains, ForwardBackward) - Massive 16-voice stacked square unison
    tables_.push_back(makeTable(
        "analog_square_x16", "Square*16",
        GraintableCategory::Analog, MotionPattern::ForwardBackward, 11.5f, 48,
        [](double u, double p, std::size_t, std::size_t)
        {
            double sum = 0.0;
            for (int v = 0; v < 16; ++v)
            {
                const double spread = (static_cast<double>(v) - 7.5) / 7.5;
                const double vp = p + spread * (0.18 + 1.65 * u) + 0.07 * std::sin(v * 1.7);
                for (int h = 1; h <= 21; h += 2)
                    sum += (1.0 / static_cast<double>(h)) * std::sin(kTwoPi * static_cast<double>(h) * vp);
            }
            return std::tanh(sum * 0.14);
        }));

    // 33. Analog: Sawtooth (32 grains, ForwardBackward) - Classic bandlimited analog sawtooth
    tables_.push_back(makeTable(
        "analog_sawtooth", "Sawtooth",
        GraintableCategory::Analog, MotionPattern::ForwardBackward, 9.0f, 32,
        [](double u, double p, std::size_t, std::size_t)
        {
            const int maxHarm = 6 + static_cast<int>(u * 36.0);
            double sum = 0.0;
            for (int h = 1; h <= maxHarm; ++h)
            {
                const double roll = std::cos(0.5 * kPi * static_cast<double>(h) / static_cast<double>(maxHarm + 2));
                sum += (roll / static_cast<double>(h)) * std::sin(kTwoPi * static_cast<double>(h) * p);
            }
            return std::tanh(sum * 0.85);
        }));

    // 34. Analog: Sawtooth*16 (48 grains, ForwardBackward) - Dense 16-oscillator super-unison saw
    tables_.push_back(makeTable(
        "analog_sawtooth_x16", "Sawtooth*16",
        GraintableCategory::Analog, MotionPattern::ForwardBackward, 11.0f, 48,
        [](double u, double p, std::size_t, std::size_t)
        {
            double sum = 0.0;
            for (int v = 0; v < 16; ++v)
            {
                const double spread = (static_cast<double>(v) - 7.5) / 7.5;
                const double vp = p + spread * (0.20 + 1.85 * u) + 0.05 * std::cos(v * 2.1);
                for (int h = 1; h <= 24; ++h)
                    sum += (1.0 / static_cast<double>(h)) * std::sin(kTwoPi * static_cast<double>(h) * vp);
            }
            return std::tanh(sum * 0.13);
        }));

    // 35. Analog: PWM (48 grains, ForwardBackward) - Classic analog pulse-width sweep
    tables_.push_back(makeTable(
        "analog_pwm", "PWM",
        GraintableCategory::Analog, MotionPattern::ForwardBackward, 10.0f, 48,
        [](double u, double p, std::size_t, std::size_t)
        {
            const double duty = 0.50 - 0.43 * u;
            double sum = 0.0;
            for (int h = 1; h <= 42; ++h)
            {
                const double c = std::sin(kPi * static_cast<double>(h) * duty) / (kPi * static_cast<double>(h));
                sum += c * std::cos(kTwoPi * static_cast<double>(h) * (p - 0.5 * duty));
            }
            return std::tanh(sum * 2.1);
        }));

    // 36. Digital: VSWaves (64 grains, ForwardBackward) - Multi-segment vector wave sequence
    tables_.push_back(makeTable(
        "digital_vswaves", "VSWaves",
        GraintableCategory::Digital, MotionPattern::ForwardBackward, 13.5f, 64,
        [](double u, double p, std::size_t, std::size_t)
        {
            const double w1 = std::sin(kTwoPi * p) + 0.45 * std::sin(kTwoPi * 3.0 * p);
            const double w2 = std::sin(kTwoPi * 2.0 * p) - 0.35 * std::sin(kTwoPi * 5.0 * p);
            const double w3 = 0.65 * std::sin(kTwoPi * 4.0 * p) + 0.35 * std::sin(kTwoPi * 7.0 * p);
            const double w4 = std::sin(kTwoPi * p + 1.8 * std::sin(kTwoPi * 3.0 * p));
            const double s = u * 3.0;
            const int seg = std::min(2, static_cast<int>(s));
            const double f = s - static_cast<double>(seg);
            const std::array<double, 4> vals = { w1, w2, w3, w4 };
            return (1.0 - f) * vals[static_cast<std::size_t>(seg)] + f * vals[static_cast<std::size_t>(seg + 1)];
        }));

    // 37. Textures: Sweeper (64 grains, ForwardBackward) - Sweeping resonant harmonic filter sweep
    tables_.push_back(makeTable(
        "tex_sweeper", "Sweeper",
        GraintableCategory::Textures, MotionPattern::ForwardBackward, 8.5f, 64,
        [](double u, double p, std::size_t, std::size_t)
        {
            const double centerH = 2.0 + 18.0 * (0.5 - 0.5 * std::cos(kPi * u));
            double sum = 0.0;
            for (int h = 1; h <= 28; ++h)
            {
                const double hd = static_cast<double>(h);
                const double d = (hd - centerH) / 3.2;
                const double resPeak = 0.25 + 1.35 * std::exp(-d * d);
                const double amp = resPeak / std::pow(hd, 0.72);
                const double ph = hd * p + 0.08 * std::sin(hd * 1.3 + u * 4.0);
                sum += amp * std::sin(kTwoPi * ph);
            }
            return std::tanh(sum * 0.42);
        }));

    // 38. Organic: Didgeridoo (48 grains, ForwardBackward) - Earthy drone with sweeping mouth-cavity harmonics
    tables_.push_back(makeTable(
        "org_didgeridoo", "Didgeridoo",
        GraintableCategory::Organic, MotionPattern::ForwardBackward, 11.0f, 48,
        [](double u, double p, std::size_t g, std::size_t i)
        {
            const double formantH = 3.0 + 10.0 * u;
            double sum = 0.90 * std::sin(kTwoPi * p) + 0.35 * std::sin(kTwoPi * 2.0 * p + 0.4);
            for (int h = 2; h <= 20; ++h)
            {
                const double hd = static_cast<double>(h);
                const double d = (hd - formantH) / 1.9;
                const double body = std::exp(-d * d);
                sum += (0.75 * body + 0.12 / hd) * std::sin(kTwoPi * hd * p + 0.25 * u);
            }
            const double breath = 0.08 * deterministicHash(static_cast<std::uint64_t>(g * 199 + i));
            return std::tanh((sum * 0.55) + breath);
        }));

    // 39. Organic: Broken Brass (48 grains, ForwardBackward) - Overblown gritty brass harmonics
    tables_.push_back(makeTable(
        "org_broken_brass", "Broken Brass",
        GraintableCategory::Organic, MotionPattern::ForwardBackward, 12.0f, 48,
        [](double u, double p, std::size_t, std::size_t)
        {
            const double drive = 1.0 + 2.4 * u;
            double sum = 0.0;
            for (int h = 1; h <= 22; ++h)
            {
                const double hd = static_cast<double>(h);
                const double split = (h % 2 == 1) ? 1.15 : 0.72;
                const double roll = std::exp(-0.08 * hd * (1.2 - 0.85 * u));
                sum += (split * roll / std::sqrt(hd)) * std::sin(kTwoPi * hd * p + 0.18 * u * hd);
            }
            return std::tanh(sum * 0.52 * drive);
        }));

    // 40. Organic: Flute (48 grains, Forward) - Breathy chiff onset fading into hollow wooden tone
    tables_.push_back(makeTable(
        "org_flute", "Flute",
        GraintableCategory::Organic, MotionPattern::Forward, 14.0f, 48,
        [](double u, double p, std::size_t g, std::size_t i)
        {
            const double chiffEnv = std::exp(-7.5 * u);
            const double tone = 0.85 * std::sin(kTwoPi * p)
                              + (0.34 - 0.12 * u) * std::sin(kTwoPi * 2.0 * p)
                              + (0.18 * (1.0 - 0.5 * u)) * std::sin(kTwoPi * 3.0 * p)
                              + 0.06 * std::sin(kTwoPi * 5.0 * p);
            const double breathNoise = deterministicHash(static_cast<std::uint64_t>(g * 271 + i));
            return std::tanh(tone + (0.28 * chiffEnv + 0.05) * breathNoise);
        }));

    // 41. Organic: Saxophone (48 grains, ForwardBackward) - Conical bore reed spectrum with formant expression
    tables_.push_back(makeTable(
        "org_saxophone", "Saxophone",
        GraintableCategory::Organic, MotionPattern::ForwardBackward, 10.5f, 48,
        [](double u, double p, std::size_t, std::size_t)
        {
            const double reedPeak = 2.5 + 5.5 * u;
            double sum = 0.72 * std::sin(kTwoPi * p);
            for (int h = 2; h <= 18; ++h)
            {
                const double hd = static_cast<double>(h);
                const double d = (hd - reedPeak) / 2.4;
                const double w = (0.45 * std::exp(-d * d) + 0.30 / hd);
                sum += w * std::sin(kTwoPi * hd * p + 0.25 * (hd - 1.0));
            }
            return std::tanh(sum * 0.65);
        }));

    // 42. Organic: Acoustic Guitar (48 grains, Forward) - Crisp pluck attack decaying into warm string body
    tables_.push_back(makeTable(
        "org_acoustic_guitar", "Acoustic Guitar",
        GraintableCategory::Organic, MotionPattern::Forward, 15.0f, 48,
        [](double u, double p, std::size_t g, std::size_t i)
        {
            double sum = 0.0;
            for (int h = 1; h <= 24; ++h)
            {
                const double hd = static_cast<double>(h);
                const double damp = std::exp(-u * (0.14 * hd));
                const double bodyBoost = (h == 2 || h == 3) ? 1.35 : 1.0;
                sum += (bodyBoost * damp / std::pow(hd, 0.88)) * std::sin(kTwoPi * hd * p + 0.1 * hd);
            }
            const double pick = 0.16 * std::exp(-14.0 * u) * deterministicHash(static_cast<std::uint64_t>(g * 131 + i));
            return std::tanh(sum * 0.58 + pick);
        }));

    // 43. Digital: Vocoder Pulse (48 grains, ForwardBackward) - Formant-filtered robotic vocoder pulse sweep
    tables_.push_back(makeTable(
        "dig_vocoder_pulse", "Vocoder Pulse",
        GraintableCategory::Digital, MotionPattern::ForwardBackward, 13.0f, 48,
        [](double u, double p, std::size_t, std::size_t)
        {
            const double f1 = 2.0 + 3.0 * u;
            const double f2 = 12.0 - 6.0 * u;
            const double f3 = 16.0 + 8.0 * std::sin(kPi * u);
            double sum = 0.0;
            for (int h = 1; h <= 28; ++h)
            {
                const double hd = static_cast<double>(h);
                const double b1 = std::exp(-0.45 * (hd - f1) * (hd - f1));
                const double b2 = 0.85 * std::exp(-0.28 * (hd - f2) * (hd - f2));
                const double b3 = 0.55 * std::exp(-0.20 * (hd - f3) * (hd - f3));
                const double pulse = std::sin(kPi * hd * 0.22);
                sum += (0.12 + b1 + b2 + b3) * pulse * std::sin(kTwoPi * hd * p);
            }
            return std::tanh(sum * 0.55);
        }));

    // 44. VocalLike: Tibetan Throat (48 grains, ForwardBackward) - Deep gravelly bass drone + tuned overtone whistle
    tables_.push_back(makeTable(
        "voc_tibetan_throat", "Tibetan Throat",
        GraintableCategory::VocalLike, MotionPattern::ForwardBackward, 8.0f, 48,
        [](double u, double p, std::size_t, std::size_t)
        {
            const double overtoneH = 6.0 + 6.0 * u;
            double sum = 0.85 * std::sin(kTwoPi * p)
                       + 0.45 * std::sin(kTwoPi * 2.0 * p + 0.3)
                       + 0.28 * std::sin(kTwoPi * 3.0 * p + 0.6);
            for (int h = 4; h <= 16; ++h)
            {
                const double hd = static_cast<double>(h);
                const double d = (hd - overtoneH) / 1.05;
                sum += (0.95 * std::exp(-d * d) + 0.05) * std::sin(kTwoPi * hd * p);
            }
            return std::tanh(sum * 0.48);
        }));

    // 45. VocalLike: Male Choir (48 grains, ForwardBackward) - Warm baritone Ah->Oh->Oo vowel choir
    tables_.push_back(makeTable(
        "voc_male_choir", "Male Choir",
        GraintableCategory::VocalLike, MotionPattern::ForwardBackward, 7.5f, 48,
        [](double u, double p, std::size_t, std::size_t)
        {
            const double f1 = 5.5 - 2.7 * u;
            const double f2 = 9.5 - 4.2 * u;
            double sum = 0.45 * std::sin(kTwoPi * p);
            for (int h = 1; h <= 20; ++h)
            {
                const double hd = static_cast<double>(h);
                const double d1 = (hd - f1) / 1.8;
                const double d2 = (hd - f2) / 2.2;
                const double form = 0.9 * std::exp(-d1 * d1) + 0.65 * std::exp(-d2 * d2);
                sum += (form / std::sqrt(hd)) * std::sin(kTwoPi * hd * p + 0.14 * hd * std::sin(u * kTwoPi));
            }
            return std::tanh(sum * 0.62);
        }));

    // 46. VocalLike: Female Choir (48 grains, ForwardBackward) - Airy soprano Ee->Ah->Oo ensemble choir
    tables_.push_back(makeTable(
        "voc_female_choir", "Female Choir",
        GraintableCategory::VocalLike, MotionPattern::ForwardBackward, 8.2f, 48,
        [](double u, double p, std::size_t, std::size_t)
        {
            const double f1 = 3.2 + 2.2 * std::sin(kPi * u);
            const double f2 = 13.0 - 7.5 * u;
            double sum = 0.55 * std::sin(kTwoPi * p);
            for (int h = 1; h <= 24; ++h)
            {
                const double hd = static_cast<double>(h);
                const double d1 = (hd - f1) / 1.7;
                const double d2 = (hd - f2) / 2.6;
                const double form = 0.85 * std::exp(-d1 * d1) + 0.72 * std::exp(-d2 * d2);
                sum += (form / std::pow(hd, 0.45)) * std::sin(kTwoPi * hd * p + 0.18 * std::cos(hd + u * kTwoPi));
            }
            return std::tanh(sum * 0.54);
        }));

    // 47. Organic: Jews Harp (48 grains, ForwardBackward) - Spring twang + sharp sweeping oral resonance
    tables_.push_back(makeTable(
        "org_jews_harp", "Jews Harp",
        GraintableCategory::Organic, MotionPattern::ForwardBackward, 13.5f, 48,
        [](double u, double p, std::size_t, std::size_t)
        {
            const double mouthH = 4.0 + 13.0 * u;
            double sum = 0.42 * std::sin(kTwoPi * p);
            for (int h = 2; h <= 24; ++h)
            {
                const double hd = static_cast<double>(h);
                const double d = (hd - mouthH) / 1.3;
                const double twang = 1.25 * std::exp(-d * d) + 0.08 / hd;
                sum += twang * std::sin(kTwoPi * hd * p);
            }
            return std::tanh(sum * 0.52);
        }));

    // 48. Organic: Tabla Morph (48 grains, Forward) - Tuned membrane transient decaying into syahi ring
    tables_.push_back(makeTable(
        "org_tabla_morph", "Tabla Morph",
        GraintableCategory::Organic, MotionPattern::Forward, 16.0f, 48,
        [](double u, double p, std::size_t g, std::size_t i)
        {
            const double ring = std::exp(-3.2 * u);
            const double skin = 0.85 * std::sin(kTwoPi * p)
                              + (0.72 * ring + 0.18) * std::sin(kTwoPi * 2.0 * p + 0.5 * (1.0 - u))
                              + (0.52 * ring) * std::sin(kTwoPi * 3.0 * p + 1.2 * (1.0 - u))
                              + (0.38 * std::exp(-7.0 * u)) * std::sin(kTwoPi * 5.0 * p)
                              + (0.28 * std::exp(-10.0 * u)) * std::sin(kTwoPi * 7.0 * p);
            const double slap = 0.25 * std::exp(-12.0 * u) * deterministicHash(static_cast<std::uint64_t>(g * 313 + i));
            return std::tanh(skin * 0.58 + slap);
        }));
}

} // namespace graintable::dsp
