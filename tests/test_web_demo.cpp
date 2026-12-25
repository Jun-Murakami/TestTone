// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Jun Murakami
// Web デモの信号（wasm/src、JUCE を使わない移植）がプラグインと同じであること。
#include "TestKit.h"
#include "ParameterIDs.h"
#include "tone_generator.h"

#include <catch2/catch_test_macros.hpp>

using namespace testkit;

TEST_CASE("The web demo sounds like the plugin", "[web-demo]")
{
    for (int type = 0; type < 2; ++type)
        for (const float hz : { 100.0f, 1000.0f, 12345.0f })
        {
            const auto processor = makeProcessor();
            setParameter(*processor, tt::id::TONE_TYPE.getParamID(), static_cast<float>(type));
            setParameter(*processor, tt::id::FREQUENCY.getParamID(), hz);
            setParameter(*processor, tt::id::DBFS.getParamID(), -9.0f);
            setParameter(*processor, tt::id::ON.getParamID(), 1.0f);
            setParameter(*processor, tt::id::CH_R.getParamID(), type == 1 ? 0.0f : 1.0f);

            tt_wasm::ToneGenerator demo;
            demo.prepare(48000.0);
            demo.setType(type);
            demo.setFrequencyHz(getParameter(*processor, tt::id::FREQUENCY.getParamID()));
            demo.setLevelDbfs(getParameter(*processor, tt::id::DBFS.getParamID()));
            demo.setOn(true);
            demo.setChannelEnabled(1, type != 1);

            Buffer fromDemo(2, 48000);
            for (int start = 0; start < 48000; start += 128)
                demo.processBlock(fromDemo.getWritePointer(0, start), fromDemo.getWritePointer(1, start), 128);
            INFO("type " << type << ", " << hz << " Hz");
            CHECK(maxDifference(prepareAndRender(*processor, silence(48000), 48000.0), fromDemo) < 1.0e-5);
        }
}
