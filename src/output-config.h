#pragma once

#include <string>
#include <optional>
#include <vector>
#include <unordered_map>
#include <unordered_set>
#include <memory>
#include <list>

#include <json.hpp>

class QString;

struct VideoEncoderConfig {
    std::string id;
    std::string encoderId;
    int fpsDenumerator = 1;
    nlohmann::json encoderParams;
    std::optional<std::string> outputScene;
    // Native canvas name; absent means legacy main/scene source.
    std::optional<std::string> canvasName;
    std::optional<std::string> resolution;
};
using VideoEncoderConfigPtr = std::shared_ptr<VideoEncoderConfig>;

struct AudioTrackConfig {
    int mixer_track;
    int output_track;
};
using AudioTrackConfigPtr = std::shared_ptr<AudioTrackConfig>;

struct AudioEncoderConfig {
    std::string id;
    std::string encoderId;
    nlohmann::json encoderParams;
    int mixerId = 0;
    std::list<AudioTrackConfigPtr> audioTracks;
};
using AudioEncoderConfigPtr = std::shared_ptr<AudioEncoderConfig>; 


struct OutputTargetConfig {
    std::string id;
    std::string name;
    std::string protocol = "RTMP";
    bool syncStart = false;
    bool syncStop = false;
    // When false, this target is skipped by "Start all" / sync-start and
    // StartStreaming() refuses to start it, without losing its saved
    // settings. Lets a target be temporarily excluded (e.g. a platform
    // that's down) without deleting and re-creating it.
    bool enabled = true;

    nlohmann::json serviceParam;
    nlohmann::json outputParam;

    std::optional<std::string> videoConfig;
    std::optional<std::string> audioConfig;
};
using OutputTargetConfigPtr = std::shared_ptr<OutputTargetConfig>;


struct MultiOutputConfig {
public:
    std::list<OutputTargetConfigPtr> targets;
    std::list<VideoEncoderConfigPtr> videoConfig;
    std::list<AudioEncoderConfigPtr> audioConfig;

    OutputTargetConfigPtr FindTarget(const std::string& id) const;
    VideoEncoderConfigPtr FindVideoConfig(const std::string& id) const;
    AudioEncoderConfigPtr FindAudioConfig(const std::string& id) const;
    std::string GenerateId() const;
};

struct GlobalEditSnapshot {
    std::unordered_set<std::string> activeTargetIds;
    std::unordered_set<std::string> activeVideoConfigIds;
    std::unordered_set<std::string> activeAudioConfigIds;
};

struct GlobalConfigUpdateContext {
    std::unordered_set<std::string> updatedVideoConfigIds;
    std::unordered_set<std::string> updatedAudioEncoderNames;
    std::vector<std::string> notices;
};
template<class T, class S>
inline T FindById(std::list<T>& list, const S& id) {
    for(auto& x: list) {
        if (x->id == id)
            return x;
    }
    return nullptr;
}


MultiOutputConfig& GlobalMultiOutputConfig();

bool SaveMultiOutputConfig();
bool IsProfileConfigSaveBlocked();

bool LoadMultiOutputConfig();

// Full serialization is for private profile storage, in-memory editing and
// explicitly authorized private backups; it includes credentials.
std::string SerializeMultiOutputConfig(MultiOutputConfig& config);
std::string SerializeShareableMultiOutputConfig(MultiOutputConfig& config);
bool WritePrivateConfigFile(const QString& path, const std::string& content);

// Reject malformed root/arrays and invalid or duplicate object IDs.
std::optional<MultiOutputConfig> DeserializeMultiOutputConfig(const std::string& content);
