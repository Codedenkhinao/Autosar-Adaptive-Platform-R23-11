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

#include "ara/phm/manifest_parser.h"
#include <cstdlib>

MR_HEADER(ara::phm::SupervisionCheckpointStruct)
    MR_FIELD("shortName", shortName)
    MR_FIELD("supervisedEntityId", supervisedEntityId)
    MR_FIELD("prototypeId", prototypeId)
    MR_FIELD("checkpointId", checkpointId)
    MR_FIELD("process", process)
MR_FOOTER

MR_HEADER(ara::phm::AliveSupervisionStruct)
    MR_FIELD("shortName", shortName)
    MR_FIELD("checkpointName", checkpointName)
    MR_FIELD("expectedAliveIndications", expectedAliveIndications)
    MR_FIELD("maxMargin", maxMargin)
    MR_FIELD("minMargin", minMargin)
    MR_FIELD("aliveReferenceCycle", aliveReferenceCycle)
MR_FOOTER

MR_HEADER(ara::phm::DeadlineSupervisionStruct)
    MR_FIELD("shortName", shortName)
    MR_FIELD("checkpointTransition", checkpointTransition)
    MR_FIELD("maxDeadline", maxDeadline)
    MR_FIELD("minDeadline", minDeadline)
MR_FOOTER

MR_HEADER(ara::phm::TransitionStruct)
    MR_FIELD("shortName", shortName)
    MR_FIELD("sourceCheckpoint", sourceCheckpoint)
    MR_FIELD("targetCheckpoint", targetCheckpoint)
MR_FOOTER

MR_HEADER(ara::phm::LogicalSupervisionStruct)
    MR_FIELD("shortName", shortName)
    MR_FIELD("initialCheckpoints", initialCheckpoints)
    MR_FIELD("finalCheckpoints", finalCheckpoints)
    MR_FIELD("transitions", transitions)
MR_FOOTER

MR_HEADER(ara::phm::LocalSupervisionStruct)
    MR_FIELD("shortName", shortName)
    MR_FIELD("failedSupervisionCyclesTolerance", failedSupervisionCyclesTolerance)
    MR_FIELD("aliveSupervisions", aliveSupervisions)
    MR_FIELD("deadlineSupervisions", deadlineSupervisions)
    MR_FIELD("logicalSupervisions", logicalSupervisions)
    MR_FIELD("supervisedEntityId", supervisedEntityId)
MR_FOOTER

MR_HEADER(ara::phm::GlobalSupervisionStruct)
    MR_FIELD("shortName", shortName)
    MR_FIELD("supervisionCycle", supervisionCycle)
    MR_FIELD("expiredSupervisionCyclesTolerance", expiredSupervisionCyclesTolerance)
    MR_FIELD("localSupervisions", localSupervisions)
MR_FOOTER

MR_HEADER(ara::phm::HealthChannelExternalStruct)
    MR_FIELD("shortName", shortName)
    MR_FIELD("modeCondition", modeCondition)
    MR_FIELD("status", status)
MR_FOOTER

namespace ara
{
namespace phm
{
void ManifestParser::DoParse(const char* jsonFilePath, ara::log::Logger& logger)
{
    auto openResult = apd::manifestreader::OpenManifest(jsonFilePath);
    if (!openResult)
        logger.LogError() << "Error in opening json file";

    auto manifest = std::move(openResult).Value();

    SupervisionCheckpointParsing(manifest, logger);
    AliveSupervisionParsing(manifest, logger);
    DeadlineSupervisionParsing(manifest, logger);
    LogicalSupervisionParsing(manifest, logger);
    LocalSupervisionParsing(manifest, logger);
    GlobalSupervisionParsing(manifest, logger);
    HealthChannelExternalParsing(manifest, logger);
}

void ManifestParser::SupervisionCheckpointParsing(std::unique_ptr<apd::manifestreader::Manifest>& manifest,
    ara::log::Logger& logger)
{
    auto parsedStruct = manifest->GetArray<SupervisionCheckpointStruct>("supervisionCheckpoints");

    if (!parsedStruct)
        logger.LogError() << "Error in reading SupervisionCheckpointStruct";
    else {
        auto parsedStructs = std::move(parsedStruct).Value();

        for (auto& parsedStructsElement : parsedStructs) {
            std::array<ara::core::String, 4> tempArray{parsedStructsElement.supervisedEntityId,
                parsedStructsElement.prototypeId,
                parsedStructsElement.checkpointId,
                parsedStructsElement.process};
            /* Filled the map to collect the checkpoint related informations when needed */
            supervisionCheckpointData_.emplace(parsedStructsElement.shortName, tempArray);
        }
    }
}

void ManifestParser::AliveSupervisionParsing(std::unique_ptr<apd::manifestreader::Manifest>& manifest,
    ara::log::Logger& logger)
{
    auto parsedStruct = manifest->GetArray<AliveSupervisionStruct>("aliveSupervisions");

    if (!parsedStruct)
        logger.LogError() << "Error in reading AliveSupervisionStruct";
    else {
        std::uint32_t aliveCounter = 0;
        auto parsedStructs = std::move(parsedStruct).Value();

        for (auto& parsedStructsElement : parsedStructs) {
            /* Parsed the checkpoint and collected the related informations */
            auto itr = supervisionCheckpointData_.find(parsedStructsElement.checkpointName);
            if (itr != supervisionCheckpointData_.end()) {
                ara::core::StringView str = itr->second[2];
                std::string checkpoint = {str.begin(), str.end()};
                alive_.push_back(
                    AliveSupervisionData{LocalSupervisionIdentifier(LocalSupervisionType::ALIVE, aliveCounter),
                        static_cast<std::chrono::milliseconds>(parsedStructsElement.aliveReferenceCycle),
                        parsedStructsElement.expectedAliveIndications,
                        parsedStructsElement.maxMargin,
                        parsedStructsElement.minMargin,
                        SupervisionCheckpoint(itr->second[0], itr->second[1], stoi(checkpoint), itr->second[3])});
                aliveCounter++;
            } else
                logger.LogError() << "CheckpointName name not found as a supervisionCheckpoint";
        }
    }
}

void ManifestParser::DeadlineSupervisionParsing(std::unique_ptr<apd::manifestreader::Manifest>& manifest,
    ara::log::Logger& logger)
{
    auto parsedStruct = manifest->GetArray<DeadlineSupervisionStruct>("deadlineSupervisions");

    if (!parsedStruct)
        logger.LogError() << "Error in reading DeadlineSupervisionStruct";
    else {
        std::uint32_t deadlineCounter = 0;
        auto parsedStructs = std::move(parsedStruct).Value();

        for (auto& parsedStructsElement : parsedStructs) {
            /* Parsed the source and target checkpoints and collected the related informations */
            auto sourceItr = supervisionCheckpointData_.find(parsedStructsElement.checkpointTransition[0]);
            auto targetItr = supervisionCheckpointData_.find(parsedStructsElement.checkpointTransition[1]);
            if ((sourceItr != supervisionCheckpointData_.end()) && (targetItr != supervisionCheckpointData_.end())) {
                ara::core::StringView str = sourceItr->second[2];
                std::string checkpoint = {str.begin(), str.end()};

                ara::core::StringView str_ = targetItr->second[2];
                std::string checkpoint_ = {str_.begin(), str_.end()};

                deadline_.push_back(
                    DeadlineSupervisionData{LocalSupervisionIdentifier(LocalSupervisionType::DEADLINE, deadlineCounter),
                        static_cast<std::chrono::milliseconds>(parsedStructsElement.maxDeadline),
                        static_cast<std::chrono::milliseconds>(parsedStructsElement.minDeadline),
                        SupervisionCheckpoint(
                            sourceItr->second[0], sourceItr->second[1], stoi(checkpoint), sourceItr->second[3]),
                        SupervisionCheckpoint(
                            targetItr->second[0], targetItr->second[1], stoi(checkpoint_), sourceItr->second[3])});
                deadlineCounter++;
            } else
                logger.LogError() << "Either source or target checkpointName not found as a supervisionCheckpoint";
        }
    }
}

void ManifestParser::LogicalSupervisionParsing(std::unique_ptr<apd::manifestreader::Manifest>& manifest,
    ara::log::Logger& logger)
{
    auto parsedStruct = manifest->GetArray<LogicalSupervisionStruct>("logicalSupervisions");

    if (!parsedStruct)
        logger.LogError() << "Error in reading LogicalSupervisionStruct";
    else {
        std::uint32_t logicalCounter = 0;
        ara::core::Vector<SupervisionCheckpoint> initialCheckpointVect;
        ara::core::Vector<SupervisionCheckpoint> finalCheckpointVect;
        ara::core::Vector<std::pair<SupervisionCheckpoint, SupervisionCheckpoint>> transitionsVect;

        auto parsedStructs = std::move(parsedStruct).Value();

        for (auto& parsedStructsElement : parsedStructs) {
            /* Parsed and collected the initialCheckpoints with related informations and stored in a vector */
            for (auto& initialCheckpointElement : parsedStructsElement.initialCheckpoints) {
                auto itr = supervisionCheckpointData_.find(initialCheckpointElement);
                if (itr != supervisionCheckpointData_.end()) {
                    ara::core::StringView str = itr->second[2];
                    std::string checkpoint = {str.begin(), str.end()};
                    initialCheckpointVect.push_back(
                        SupervisionCheckpoint(itr->second[0], itr->second[1], stoi(checkpoint), itr->second[3]));
                } else
                    logger.LogError() << "Initial checkpointName name not found as a supervisionCheckpoint";
            }
            /* Parsed and collected the finalCheckpoints with related informations and stored in a vector */
            for (auto& finalCheckpointElement : parsedStructsElement.finalCheckpoints) {
                auto itr = supervisionCheckpointData_.find(finalCheckpointElement);
                if (itr != supervisionCheckpointData_.end()) {
                    ara::core::StringView str = itr->second[2];
                    std::string checkpoint = {str.begin(), str.end()};
                    finalCheckpointVect.push_back(
                        SupervisionCheckpoint(itr->second[0], itr->second[1], stoi(checkpoint), itr->second[3]));
                } else
                    logger.LogError() << "Initial checkpointName name not found as a supervisionCheckpoint";
            }
            /* Parsed the transitions and stored in a map as a pair of target checkpoint and source checkpoint
               with related information */
            for (auto& parsedTransitionElement : parsedStructsElement.transitions) {
                auto sourceItr = supervisionCheckpointData_.find(parsedTransitionElement.sourceCheckpoint);
                auto targetItr = supervisionCheckpointData_.find(parsedTransitionElement.targetCheckpoint);
                if ((sourceItr != supervisionCheckpointData_.end())
                    && (targetItr != supervisionCheckpointData_.end())) {
                    ara::core::StringView str = sourceItr->second[2];
                    std::string checkpoint = {str.begin(), str.end()};

                    ara::core::StringView str_ = targetItr->second[2];
                    std::string checkpoint_ = {str_.begin(), str_.end()};

                    transitionsVect.push_back(std::make_pair(
                        SupervisionCheckpoint(
                            targetItr->second[0], targetItr->second[1], stoi(checkpoint_), targetItr->second[3]),
                        SupervisionCheckpoint(
                            sourceItr->second[0], sourceItr->second[1], stoi(checkpoint), sourceItr->second[3])));
                } else
                    logger.LogError()
                        << "For Transition either source or target checkpointName not found as a supervisionCheckpoint";
            }

            logical_.push_back(
                LogicalSupervisionData{LocalSupervisionIdentifier(LocalSupervisionType::LOGICAL, logicalCounter),
                    initialCheckpointVect,
                    finalCheckpointVect,
                    transitionsVect});
            logicalCounter++;
            /* Clear the containers before filling the second element */
            initialCheckpointVect.clear();
            finalCheckpointVect.clear();
            transitionsVect.clear();
        }
    }
}

void ManifestParser::LocalSupervisionParsing(std::unique_ptr<apd::manifestreader::Manifest>& manifest,
    ara::log::Logger& logger)
{
    auto parsedStruct = manifest->GetArray<LocalSupervisionStruct>("localSupervisions");

    if (!parsedStruct)
        logger.LogError() << "Error in reading LocalSupervisionStruct";
    else {
        auto parsedStructs = std::move(parsedStruct).Value();

        for (auto& parsedStructsElement : parsedStructs) {
            /* Filled a map to collect failedSupervisionCyclesTolerance parameter for specific supervisedEntityId */
            localSupervisionTolerance_.emplace(
                parsedStructsElement.supervisedEntityId, parsedStructsElement.failedSupervisionCyclesTolerance);
        }
    }
}

void ManifestParser::GlobalSupervisionParsing(std::unique_ptr<apd::manifestreader::Manifest>& manifest,
    ara::log::Logger& logger)
{
    auto parsedStruct = manifest->GetArray<GlobalSupervisionStruct>("globalSupervisions");

    if (!parsedStruct)
        logger.LogError() << "Error in reading GlobalSupervisionStruct";
    else {
        auto parsedStructs = std::move(parsedStruct).Value();

        for (auto& parsedStructsElement : parsedStructs) {
            expiredSupervisionTolerance_ = parsedStructsElement.expiredSupervisionCyclesTolerance;
            supervisionCycle_ = parsedStructsElement.supervisionCycle;
        }
    }
}

void ManifestParser::HealthChannelExternalParsing(std::unique_ptr<apd::manifestreader::Manifest>& manifest,
    ara::log::Logger& logger)
{
    auto parsedStruct = manifest->GetArray<HealthChannelExternalStruct>("healthChannelExternalStatus");

    if (!parsedStruct)
        logger.LogError() << "Error in reading HealthChannelExternalStruct";
    else
        auto parsedStructs = std::move(parsedStruct).Value();
    /* Continue code according to requirements */
}

} /* namespace phm */
} /* namespace ara */
