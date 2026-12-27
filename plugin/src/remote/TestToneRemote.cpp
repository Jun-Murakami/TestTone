// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Jun Murakami
#include "TestToneRemote.h"

#include "../ParameterIDs.h"
#include "../PluginProcessor.h"
#include "Version.h"

namespace tt::remote
{
    jmremote::JuceRemoteSession::Product makeProduct(TestToneAudioProcessor& processor)
    {
        jmremote::JuceRemoteSession::Product product;
        product.pluginType = "testtone";
        product.pluginName = TESTTONE_PRODUCT_NAME;
        product.pluginVersion = TESTTONE_VERSION_STRING;
        product.exposedParamIds = { tt::id::TONE_TYPE.getParamID().toStdString(),
                                    tt::id::FREQUENCY.getParamID().toStdString(),
                                    tt::id::DBFS.getParamID().toStdString(),
                                    tt::id::ON.getParamID().toStdString(),
                                    tt::id::CH_L.getParamID().toStdString(),
                                    tt::id::CH_R.getParamID().toStdString(),
                                    tt::id::BYPASS.getParamID().toStdString() };

        // テスト信号ジェネレータなのでメーターは無い（readMeters / readSpectrum も設定しない）
        product.meterLayout.levelFields = {};
        product.meterLayout.spectrumBins = 0;

        // Editor の channelLayoutChanged と同じ値（getMainBusNumOutputChannels）。メッセージスレッドで
        //  10Hz で作り、変化したときだけ送る（pollState）。mono バスでは CH_R が効かないので、スマホは
        //  これを見て R を隠す。
        product.buildStateJson = [&processor]
        {
            const int n = juce::jlimit(1, 2, processor.getMainBusNumOutputChannels());
            return std::string(R"({"numChannels":)") + std::to_string(n) + "}";
        };
        product.pollState = true;
        return product;
    }
}
