// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Jun Murakami
#pragma once

// スマホリモート（JmRemote）の製品結線層。TESTTONE_ENABLE_REMOTE のときだけビルドする。
//  接続・自動 ON・状態保存・トラック名は JmRemote の JuceRemoteSession が持ち、
//  ここは「TestTone がスマホに何を見せるか」だけを決める（JmRemote docs/04 の 3 層構造）。

#include <JuceRemoteSession.h>

class TestToneAudioProcessor;

namespace tt::remote
{
    // pluginType "testtone"（JmRemote protocol の TestToneState）:
    //  - パラメータ: TONE_TYPE / FREQUENCY / DBFS / ON / CH_L / CH_R / BYPASS
    //  - メーター: なし（levelFields 空・spectrumBins 0。ハブへは "meters" 機能を名乗らない）
    //  - 状態: { numChannels }（メインの出力バスが mono なら 1）。変化したときだけ送る
    //  - コマンド: ui.identify のみ（JuceRemoteSession が処理する）
    jmremote::JuceRemoteSession::Product makeProduct(TestToneAudioProcessor& processor);
}
