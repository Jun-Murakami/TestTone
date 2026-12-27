// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Jun Murakami
#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_core/juce_core.h>

#include "ParameterIDs.h"
#include "dsp/ToneGenerator.h"
#include "util/BypassSwitch.h"

#include <memory>

#if TESTTONE_ENABLE_REMOTE
 #include "remote/TestToneRemote.h"
#endif

class TestToneAudioProcessor : public juce::AudioProcessor
{
public:
    TestToneAudioProcessor();
    ~TestToneAudioProcessor() override;

    const juce::String getName() const override;
    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    bool isBusesLayoutSupported(const juce::AudioProcessor::BusesLayout& layouts) const override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    bool hasEditor() const override;
    juce::AudioProcessorEditor* createEditor() override;

    double getTailLengthSeconds() const override;
    bool acceptsMidi() const override;
    bool producesMidi() const override;
    bool isMidiEffect() const override;

    int getNumPrograms() override;
    int getCurrentProgram() override;
    void setCurrentProgram(int) override;
    const juce::String getProgramName(int) override;
    void changeProgramName(int, const juce::String&) override;
    void getStateInformation(juce::MemoryBlock& destData) override;
    void setStateInformation(const void* data, int sizeInBytes) override;
    void updateTrackProperties(const TrackProperties& properties) override;
    // DAW のバイパスとスマホのバイパスボタンが、同じ BYPASS パラメータを動かすようにする
    juce::AudioProcessorParameter* getBypassParameter() const override;

    juce::AudioProcessorValueTreeState& getState() { return parameters; }

    // スマホリモート（JmRemote）。リモート機能なしのビルドでも Editor が同じ API で扱えるようにする。
    struct RemoteInfo
    {
        bool available = false; // このビルドにリモート機能が入っているか（TESTTONE_ENABLE_REMOTE）
        bool enabled = false;   // 利用者が OFF にしていない（JmRemote Hub が動いていれば自動でつながる）
        bool running = false;   // ハブを見つけて接続処理が動いている
        bool connected = false; // ハブに登録済み
        juce::String status { "Off" };
    };
    RemoteInfo getRemoteInfo() const;
    // Editor の Remote ボタン（メッセージスレッド）
    void setRemoteEnabled(bool enabled);
    // スマホで Identify が押されたら一度だけ true（Editor が枠を点滅させる）
    bool consumeRemoteIdentifyRequest();
#if TESTTONE_ENABLE_REMOTE
    // スマホの Identify でエディタが閉じていたら、DAW に開くよう頼む（VST3。CLAP は接続部品が直接頼む）
    juce::VST3ClientExtensions* getVST3ClientExtensions() override;
#endif
    // JmRemote Hub が動いているか（ユーザー専用の hub.json を読むだけ）。Remote ボタンを押したときに使う
    bool isRemoteHubRunning() const;

private:
    juce::AudioProcessorValueTreeState parameters;
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

    audioutil::BypassSwitch bypassSwitch; // audio thread のみ（prepare を除く）

    tt::dsp::ToneGenerator generator;

#if TESTTONE_ENABLE_REMOTE
    // デストラクタの最初に破棄する（通信スレッドを止めてから他のメンバーが消えるように）。
    std::unique_ptr<jmremote::JuceRemoteSession> remote;
#endif

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(TestToneAudioProcessor)
};
