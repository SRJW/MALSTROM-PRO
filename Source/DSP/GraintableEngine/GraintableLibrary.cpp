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
                     Fn&& generator)
{
    Graintable table;
    table.id = id;
    table.name = name;
    table.category = category;
    table.motionPattern = pattern;
    table.defaultMotionRateGrainsPerSec = defaultRate;
    table.grains.resize(numGrains);

    std::array<float, Grain::kLength> raw {};
    for (std::size_t g = 0; g < numGrains; ++g)
    {
        const double u = (numGrains > 1)
            ? static_cast<double>(g) / static_cast<double>(numGrains - 1)
            : 0.0;

        for (std::size_t i = 0; i < Grain::kLength; ++i)
        {
            const double phase = static_cast<double>(i) / static_cast<double>(Grain::kLength);
            raw[i] = static_cast<float>(generator(u, phase, g, i));
        }

        table.grains[g].buildFromSamples(raw, true);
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
    tables_.reserve(16);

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
}

} // namespace graintable::dsp
