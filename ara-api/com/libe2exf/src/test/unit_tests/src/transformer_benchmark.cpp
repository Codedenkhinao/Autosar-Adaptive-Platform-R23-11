// --------------------------------------------------------------------------
// |              _    _ _______     .----.      _____         _____        |
// |         /\  | |  | |__   __|  .  ____ .    / ____|  /\   |  __ \       |
// |        /  \ | |  | |  | |    .  / __ \ .  | (___   /  \  | |__) |      |
// |       / /\ \| |  | |  | |   .  / / / / v   \___ \ / /\ \ |  _  /       |
// |      / /__\ \ |__| |  | |   . / /_/ /  .   ____) / /__\ \| | \ \       |
// |     /________\____/   |_|   ^ \____/  .   |_____/________\_|  \_\      |
// |                              . _ _  .                                  |
// --------------------------------------------------------------------------
//
// All Rights Reserved.
// Any use of this source code is subject to a license agreement with the
// AUTOSAR development cooperation.
// More information is available at www.autosar.org.
//
// Disclaimer
//
// This work (specification and/or software implementation) and the material
// contained in it, as released by AUTOSAR, is for the purpose of information
// only. AUTOSAR and the companies that have contributed to it shall not be
// liable for any use of the work.
//
// The material contained in this work is protected by copyright and other
// types of intellectual property rights. The commercial exploitation of the
// material contained in this work requires a license to such intellectual
// property rights.
//
// This work may be utilized or reproduced without any modification, in any
// form or by any means, for informational purposes only. For any other
// purpose, no part of the work may be utilized or reproduced, in any form
// or by any means, without permission in writing from the publisher.
//
// The work has been developed for automotive applications only. It has
// neither been developed, nor tested for non-automotive applications.
//
// The word AUTOSAR and the AUTOSAR logo are registered trademarks.
// --------------------------------------------------------------------------

#include <iostream>
#include <memory>
#include <utility>
#include <benchmark/benchmark.h>
#include <ara/com/e2exf/transformer.h>

namespace buffer = apd::crc;
namespace e2exf = ara::com::e2exf;

static ara::core::String jsonPath(JSON_P04_CONFIG);
static ara::core::String xmlPath(XML_P04_CONFIG);

class TransformerConfigFixture : public benchmark::Fixture
{
protected:
    std::unique_ptr<e2exf::Transformer> transformer;

public:
    TransformerConfigFixture()
        : transformer{std::make_unique<e2exf::Transformer>(jsonPath, e2exf::ConfigurationFormat::JSON)}
    { }
};

static void ReadJSONConfigurationBenchmark(benchmark::State& state)
{
    while (state.KeepRunning()) {
        std::unique_ptr<e2exf::Transformer> transformer(
            new e2exf::Transformer(jsonPath, e2exf::ConfigurationFormat::JSON));
    }
}

static void ReadXMLConfigurationBenchmark(benchmark::State& state)
{
    while (state.KeepRunning()) {
        std::unique_ptr<e2exf::Transformer> transformer(
            new e2exf::Transformer(xmlPath, e2exf::ConfigurationFormat::XML));
    }
}
BENCHMARK(ReadJSONConfigurationBenchmark);
BENCHMARK(ReadXMLConfigurationBenchmark);

BENCHMARK_DEFINE_F(TransformerConfigFixture, ProtectInPlaceBenchmark)(benchmark::State& state)
{
    while (state.KeepRunning()) {
        state.PauseTiming();
        buffer::Buffer inputBuffer(static_cast<size_t>(state.range_x()));
        state.ResumeTiming();

        transformer->Protect(1234U, inputBuffer);
    }
}

BENCHMARK_DEFINE_F(TransformerConfigFixture, CheckInPlaceBenchmark)(benchmark::State& state)
{
    while (state.KeepRunning()) {
        state.PauseTiming();
        buffer::Buffer inputBuffer(static_cast<size_t>(state.range_x()));
        transformer->Protect(1234U, inputBuffer);
        state.ResumeTiming();

        static_cast<void>(transformer->Check(1234U, inputBuffer));
    }
}

BENCHMARK_DEFINE_F(TransformerConfigFixture, ProtectOutOfPlaceBenchmark)(benchmark::State& state)
{
    while (state.KeepRunning()) {
        state.PauseTiming();
        buffer::Buffer outputBuffer;
        buffer::Buffer inputBuffer(static_cast<size_t>(state.range_x()));
        state.ResumeTiming();

        transformer->ProtectOutOfPlace(1234U, inputBuffer, outputBuffer);
    }
}

BENCHMARK_DEFINE_F(TransformerConfigFixture, CheckOutOfPlaceBenchmark)(benchmark::State& state)
{
    while (state.KeepRunning()) {
        state.PauseTiming();
        buffer::Buffer outputBuffer;
        buffer::Buffer inputBuffer(static_cast<size_t>(state.range_x()));
        transformer->ProtectOutOfPlace(1234U, inputBuffer, outputBuffer);
        state.ResumeTiming();

        transformer->CheckOutOfPlace(1234U, inputBuffer, outputBuffer);
    }
}

BENCHMARK_REGISTER_F(TransformerConfigFixture, ProtectInPlaceBenchmark)
    ->Arg(128)
    ->Arg(256)
    ->Arg(512)
    ->Arg(1024)
    ->Arg(2048);  //    ->Arg(4096);

BENCHMARK_REGISTER_F(TransformerConfigFixture, ProtectOutOfPlaceBenchmark)
    ->Arg(128)
    ->Arg(256)
    ->Arg(512)
    ->Arg(1024)
    ->Arg(2048);  //    ->Arg(4096);

BENCHMARK_REGISTER_F(TransformerConfigFixture, CheckInPlaceBenchmark)
    ->Arg(128)
    ->Arg(256)
    ->Arg(512)
    ->Arg(1024)
    ->Arg(2048);  //    ->Arg(4096);

BENCHMARK_REGISTER_F(TransformerConfigFixture, CheckOutOfPlaceBenchmark)
    ->Arg(128)
    ->Arg(256)
    ->Arg(512)
    ->Arg(1024)
    ->Arg(2048);  //    ->Arg(4096);

// BENCHMARK_MAIN();
int main(int argc, char** argv)
{
    if (argc >= 2) {
        jsonPath = ara::core::String(argv[1]);
    }
    if (argc >= 3) {
        xmlPath = ara::core::String(argv[2]);
    }
    ::benchmark::Initialize(&argc, argv);
    ::benchmark::RunSpecifiedBenchmarks();
}
