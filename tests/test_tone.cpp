// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Jun Murakami
// テスト信号の正確さ: 音量、周波数、ピンクノイズの傾き、ミュート。
#include "TestKit.h"
#include "ParameterIDs.h"

#include <juce_dsp/juce_dsp.h>

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include <algorithm>
#include <cmath>

using namespace testkit;
using Catch::Matchers::WithinAbs;

namespace
{
Buffer generate(juce::AudioProcessor& processor, double sampleRate, int numSamples)
{
    // 入力に何が来ても、テスト信号だけが出る
    return prepareAndRender(processor, noise(0.0, numSamples), sampleRate);
}

std::unique_ptr<juce::AudioProcessor> makeTone(float hz, float levelDb)
{
    auto p = makeProcessor();
    setParameter(*p, tt::id::FREQUENCY.getParamID(), hz);
    setParameter(*p, tt::id::DBFS.getParamID(), levelDb);
    setParameter(*p, tt::id::ON.getParamID(), 1.0f);
    return p;
}
} // namespace

TEST_CASE("A new instance is silent, whatever comes in", "[tone]")
{
    const auto processor = makeProcessor();
    CHECK(identical(generate(*processor, 48000.0, 48000), silence(48000)));
}

TEST_CASE("The sine has the set level and frequency", "[tone]")
{
    for (const double sampleRate : { 44100.0, 48000.0, 96000.0, 192000.0 })
        for (const float hz : { 20.0f, 440.0f, 1000.0f, 15000.0f })
            for (const float level : { 0.0f, -18.0f, -60.0f })
            {
                INFO(sampleRate << " Hz: " << hz << " Hz at " << level << " dBFS");
                const auto processor = makeTone(hz, level);
                const int n = static_cast<int>(sampleRate);
                const auto output = generate(*processor, sampleRate, n);
                const double set = getParameter(*processor, tt::id::FREQUENCY.getParamID());
                CHECK_THAT(set, WithinAbs(hz, hz * 1.0e-3));
                CHECK_THAT(toneDb(output, 0, sampleRate, set, 0, n), WithinAbs(level, 0.05));
                CHECK(peakDb(output) <= level + 1.0e-3);
                // 全体の音量も正弦波 1 本ぶんしかない = 歪みやノイズが混ざっていない
                CHECK_THAT(rmsDb(output, 0), WithinAbs(level - 3.0103, 0.05));
            }
}

TEST_CASE("The sine has no step at block borders", "[tone]")
{
    const auto processor = makeTone(997.0f, 0.0f);
    const auto output = generate(*processor, 48000.0, 48000);
    const float largestStep = 2.0f * std::sin(juce::MathConstants<float>::pi * 997.0f / 48000.0f) + 1.0e-3f;
    float worst = 0.0f;
    for (int i = 1; i < output.getNumSamples(); ++i)
        worst = std::max(worst, std::abs(output.getSample(0, i) - output.getSample(0, i - 1)));
    CHECK(worst <= largestStep);
}

TEST_CASE("Channel switches mute one side", "[tone]")
{
    const auto processor = makeTone(1000.0f, -6.0f);
    setParameter(*processor, tt::id::CH_L.getParamID(), 0.0f);
    const auto rightOnly = generate(*processor, 48000.0, 4800);
    CHECK(rightOnly.getMagnitude(0, 0, 4800) == 0.0f);
    CHECK_THAT(peakDb(rightOnly, 1, 0, 4800), WithinAbs(-6.0, 0.01));

    setParameter(*processor, tt::id::CH_L.getParamID(), 1.0f);
    setParameter(*processor, tt::id::CH_R.getParamID(), 0.0f);
    const auto leftOnly = generate(*processor, 48000.0, 4800);
    CHECK_THAT(peakDb(leftOnly, 0, 0, 4800), WithinAbs(-6.0, 0.01));
    CHECK(leftOnly.getMagnitude(1, 0, 4800) == 0.0f);
}

TEST_CASE("Pink noise falls by 3 dB per octave and stays under its level", "[tone]")
{
    const auto processor = makeTone(1000.0f, -6.0f);
    setParameter(*processor, tt::id::TONE_TYPE.getParamID(), 1.0f);
    constexpr int order = 12, size = 1 << order, frames = 200;
    const auto output = generate(*processor, 48000.0, size * frames);
    CHECK(peakDb(output) <= -6.0);

    juce::dsp::FFT fft(order);
    std::vector<double> power(size / 2, 0.0);
    std::vector<float> data(size * 2);
    for (int f = 0; f < frames; ++f)
    {
        std::fill(data.begin(), data.end(), 0.0f);
        for (int i = 0; i < size; ++i)
            data[static_cast<size_t>(i)] = output.getSample(0, f * size + i)
                                         * (0.5f - 0.5f * std::cos(juce::MathConstants<float>::twoPi * static_cast<float>(i) / size));
        fft.performFrequencyOnlyForwardTransform(data.data());
        for (int i = 0; i < size / 2; ++i)
            power[static_cast<size_t>(i)] += static_cast<double>(data[static_cast<size_t>(i)]) * data[static_cast<size_t>(i)];
    }
    // オクターブごとの平均パワー密度
    const auto densityDb = [&](double hz)
    {
        const int from = juce::roundToInt(hz / std::sqrt(2.0) * size / 48000.0), to = juce::roundToInt(hz * std::sqrt(2.0) * size / 48000.0);
        double sum = 0.0;
        for (int i = from; i < to; ++i)
            sum += power[static_cast<size_t>(i)];
        return 10.0 * std::log10(sum / (to - from));
    };
    // 7 段の簡易な方式なので、理想の直線からのずれを 2.5 dB まで許す
    for (const double hz : { 500.0, 1000.0, 2000.0, 4000.0, 8000.0 })
    {
        INFO(hz << " Hz");
        CHECK_THAT(densityDb(hz) - densityDb(2000.0), WithinAbs(-3.0103 * std::log2(hz / 2000.0), 2.5));
    }
}
