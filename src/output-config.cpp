#include "output-config.h"
#include "pch.h"

#include <obs.h>
#include <obs-frontend-api.h>
#include <random>
#include <filesystem>
#include <unordered_set>
#include <algorithm>
#include <util/platform.h>
#include "json-util.hpp"
#include <QFile>
#include <QFileInfo>
#include <QSaveFile>
#ifdef Q_OS_UNIX
#include "private-config-file.h"
#endif


MultiOutputConfig& GlobalMultiOutputConfig()
{
    static MultiOutputConfig instance;
    return instance;
}


static nlohmann::json SaveTarget(OutputTargetConfig& config) {
    nlohmann::json json;
    json["id"] = config.id;
    json["name"] = config.name;
    json["protocol"] = config.protocol;
    json["service-param"] = config.serviceParam;
    json["output-param"] = config.outputParam;
    json["sync-start"] = config.syncStart;
    json["sync-stop"] = config.syncStop;
    json["enabled"] = config.enabled;
    if (config.videoConfig.has_value())
        json["video-config"] = *config.videoConfig;
    if (config.audioConfig.has_value())
        json["audio-config"] = *config.audioConfig;
    return json;
}

static nlohmann::json SaveVideoConfig(VideoEncoderConfig& config) {
    nlohmann::json json;
    json["id"] = config.id;
    json["encoder"] = config.encoderId;
    json["param"] = config.encoderParams;
    if (config.canvasName.has_value())
        json["canvas"] = *config.canvasName;
    if (config.outputScene.has_value())
        json["scene"] = *config.outputScene;
    if (config.resolution.has_value())
        json["resolution"] = *config.resolution;
    json["fps-denumerator"] = config.fpsDenumerator;
    return json;
}

static nlohmann::json SaveAudioTrackConfig(AudioTrackConfig &config) {
	nlohmann::json json;
	json["mixer_track"] = config.mixer_track;
	json["output_track"] = config.output_track;
	return json;
}

static nlohmann::json SaveAudioConfig(AudioEncoderConfig& config) {
    nlohmann::json json;
    json["id"] = config.id;
    json["encoder"] = config.encoderId;
    json["param"] = config.encoderParams;
    json["mixerId"] = config.mixerId;


    nlohmann::json audio_tracks(nlohmann::json::value_t::array);
    for(auto& track: config.audioTracks) {
        audio_tracks.push_back(SaveAudioTrackConfig(*track));
    }

    json["audioTracks"] = audio_tracks;

    return json;
}

static std::string SaveMultiOutputConfig(MultiOutputConfig& config, bool shareable = false) {
    nlohmann::json json;

    std::unordered_set<std::string> videoconfig_in_use;
    std::unordered_set<std::string> audioconfig_in_use;

    int target_count = 0, videocfg_count = 0, audiocfg_count = 0;

    nlohmann::json targets(nlohmann::json::value_t::array);
    for(auto& target: config.targets) {
        auto serialized = SaveTarget(*target);
        if (shareable) {
            // URLs, stream keys and arbitrary protocol parameters can all
            // contain credentials; do not rely on a list of secret names.
            serialized["service-param"] = nlohmann::json::object();
            serialized["output-param"] = nlohmann::json::object();
            serialized["enabled"] = false;
        }
        targets.push_back(std::move(serialized));
        if (target->videoConfig.has_value())
            videoconfig_in_use.insert(*target->videoConfig);
        if (target->audioConfig.has_value())
            audioconfig_in_use.insert(*target->audioConfig);
        ++target_count;
    }

    nlohmann::json video_configs(nlohmann::json::value_t::array);
    for(auto& video_config: config.videoConfig) {
        if (videoconfig_in_use.find(video_config->id) != videoconfig_in_use.end()) {
            auto serialized = SaveVideoConfig(*video_config);
            if (shareable)
                serialized["param"] = nlohmann::json::object();
            video_configs.push_back(std::move(serialized));
        }
        ++videocfg_count;
    }

    nlohmann::json audio_configs(nlohmann::json::value_t::array);
    for(auto& audio_config: config.audioConfig) {
        if (audioconfig_in_use.find(audio_config->id) != audioconfig_in_use.end()) {
            auto serialized = SaveAudioConfig(*audio_config);
            if (shareable)
                serialized["param"] = nlohmann::json::object();
            audio_configs.push_back(std::move(serialized));
        }
        ++audiocfg_count;
    }

    json["targets"] = targets;
    json["video_configs"] = video_configs;
    json["audio_configs"] = audio_configs;

    blog(LOG_INFO, TAG "Save %d targets, %d video configs, %d audio configs", target_count, videocfg_count, audiocfg_count);

    return json.dump();
}




static OutputTargetConfigPtr LoadTargetConfig(nlohmann::json& json) {
    auto id = GetJsonField<std::string>(json, "id");
    if (!id.has_value())
        return {};

    auto config = std::make_shared<OutputTargetConfig>();
    config->id = *id;
    config->name = GetJsonField<std::string>(json, "name").value_or("");
    config->protocol = GetJsonField<std::string>(json, "protocol").value_or("RTMP"); // for compatibility
    config->syncStart = GetJsonField<bool>(json, "sync-start").value_or(false);
    config->syncStop = GetJsonField<bool>(json, "sync-stop").value_or(config->syncStart);
    config->enabled = GetJsonField<bool>(json, "enabled").value_or(true);
    config->serviceParam = GetJsonField<nlohmann::json>(json, "service-param").value_or(nlohmann::json{});
    config->outputParam = GetJsonField<nlohmann::json>(json, "output-param").value_or(nlohmann::json{});
    config->videoConfig = GetJsonField<std::string>(json, "video-config");
    config->audioConfig = GetJsonField<std::string>(json, "audio-config");

    return config;
}

static VideoEncoderConfigPtr LoadVideoConfig(nlohmann::json& json) {
    auto id = GetJsonField<std::string>(json, "id");
    if (!id.has_value())
        return {};

    auto config = std::make_shared<VideoEncoderConfig>();
    config->id = *id;
    config->encoderId = GetJsonField<std::string>(json, "encoder").value_or("");
    config->outputScene = GetJsonField<std::string>(json, "scene");
    config->canvasName = GetJsonField<std::string>(json, "canvas");
    config->resolution = GetJsonField<std::string>(json, "resolution");
    config->fpsDenumerator = GetJsonField<int>(json, "fps-denumerator").value_or(1);
    config->encoderParams = GetJsonField<nlohmann::json>(json, "param").value_or(nlohmann::json{});

    return config;
}

static AudioTrackConfigPtr LoadAudioTrackConfig(nlohmann::json& json) {
    auto config = std::make_shared<AudioTrackConfig>();
    config->mixer_track = GetJsonField<int>(json, "mixer_track").value_or(0);
    config->output_track = GetJsonField<int>(json, "output_track").value_or(0);

    return config;
}

static AudioEncoderConfigPtr LoadAudioConfig(nlohmann::json& json) {
    auto id = GetJsonField<std::string>(json, "id");
    if (!id.has_value())
        return {};
    
    auto config = std::make_shared<AudioEncoderConfig>();
    config->id = *id;
    config->encoderId = GetJsonField<std::string>(json, "encoder").value_or("");
    config->mixerId = GetJsonField<int>(json, "mixerId").value_or(0);
    config->encoderParams = GetJsonField<nlohmann::json>(json, "param").value_or(nlohmann::json{});

    auto it = json.find("audioTracks");
    if (it != json.end() && it->type() == nlohmann::json::value_t::array) {
        for(auto& audio_track_json: *it) {
            if (audio_track_json.type() != nlohmann::json::value_t::object)
                continue;
            auto audio_track = LoadAudioTrackConfig(audio_track_json);
            if (audio_track)
                config->audioTracks.emplace_back(audio_track);
        }
    }

    return config;
}

static std::optional<MultiOutputConfig> LoadMultiOutputConfig(const std::string& content) {
    try {
        int target_count = 0, videocfg_count = 0, audiocfg_count = 0;

        auto json = nlohmann::json::parse(content);
        MultiOutputConfig config;
        auto it = json.find("targets");
        if (it != json.end() && it->type() == nlohmann::json::value_t::array) {
            for(auto& target_json: *it) {
                if (target_json.type() != nlohmann::json::value_t::object)
                    continue;
                auto target = LoadTargetConfig(target_json);
                if (target)
                    config.targets.emplace_back(target);
                ++target_count;
            }
        }

        it = json.find("video_configs");
        if (it != json.end() && it->type() == nlohmann::json::value_t::array) {
            for(auto& video_enc_json: *it) {
                if (video_enc_json.type() != nlohmann::json::value_t::object)
                    continue;
                auto video_enc = LoadVideoConfig(video_enc_json);
                if (video_enc) {
                    config.videoConfig.emplace_back(video_enc);
                }
                ++videocfg_count;
            }
        }

        it = json.find("audio_configs");
        if (it != json.end() && it->type() == nlohmann::json::value_t::array) {
            for(auto& audio_enc_json: *it) {
                if (audio_enc_json.type() != nlohmann::json::value_t::object)
                    continue;
                auto audio_enc = LoadAudioConfig(audio_enc_json);
                if (audio_enc) {
                    config.audioConfig.emplace_back(audio_enc);
                }
                ++audiocfg_count;
            }
        }

        blog(LOG_INFO, TAG "Load %d targets, %d video configs, %d audio configs", target_count, videocfg_count, audiocfg_count);
        
        return config;
    }
    catch(const std::exception&) {
        blog(LOG_ERROR, TAG "Failed to parse configuration JSON (details suppressed).");
        return std::nullopt;
    }
}

std::string SerializeMultiOutputConfig(MultiOutputConfig& config) {
    return SaveMultiOutputConfig(config);
}

std::optional<MultiOutputConfig> DeserializeMultiOutputConfig(const std::string& content) {
    try {
        auto parsed = nlohmann::json::parse(content);
        if (!parsed.is_object() || !parsed.contains("targets") || !parsed["targets"].is_array())
            return std::nullopt;
        for (const char* key : {"targets", "video_configs", "audio_configs"}) {
            if (!parsed.contains(key))
                continue;
            if (!parsed[key].is_array())
                return std::nullopt;
            std::unordered_set<std::string> ids;
            for (const auto& item : parsed[key]) {
                if (!item.is_object() || !item.contains("id") || !item["id"].is_string()
                    || item["id"].get<std::string>().empty()
                    || !ids.insert(item["id"].get<std::string>()).second)
                    return std::nullopt;
            }
        }
    } catch (const std::exception&) {
        return std::nullopt;
    }
    return LoadMultiOutputConfig(content);
}

std::string SerializeShareableMultiOutputConfig(MultiOutputConfig& config)
{
    return SaveMultiOutputConfig(config, true);
}

bool WritePrivateConfigFile(const QString& path, const std::string& content)
{
#ifdef Q_OS_UNIX
    return private_config::Write(QFile::encodeName(path).toStdString(), content);
#else
    // Best effort on other platforms; Qt permissions are not a Windows
    // ACL security boundary. POSIX mode guarantees are tested on Linux.
    QSaveFile file(path);
    file.setDirectWriteFallback(false);
    if (QFileInfo(path).isSymLink() || !file.open(QIODevice::WriteOnly)
        || !file.setPermissions(QFileDevice::ReadOwner | QFileDevice::WriteOwner))
        return false;
    if (file.write(content.data(), static_cast<qint64>(content.size()))
        != static_cast<qint64>(content.size())) {
        file.cancelWriting();
        return false;
    }
    return file.commit();
#endif
}

static QString blockedProfilePath;

static QString ProfileConfigPath()
{
    auto profiledir = obs_frontend_get_current_profile_path();
    if (!profiledir)
        return {};
    auto path = QString::fromUtf8(profiledir) + "/obs-multi-rtmp.json";
    bfree(profiledir);
    return path;
}

static bool ProtectLegacyCopies(const QString& path)
{
#ifdef Q_OS_UNIX
    const auto name = QFile::encodeName(path).toStdString();
    // Attempt all known copies even if an earlier one is unsafe.
    const auto primary = private_config::Protect(name);
    const auto backup = private_config::Protect(name + ".bak");
    const auto temp = private_config::Protect(name + ".tmp");
    return primary != private_config::Result::Error
        && backup != private_config::Result::Error
        && temp != private_config::Result::Error;
#else
    (void)path;
    return true;
#endif
}

bool SaveMultiOutputConfig()
{
    const auto path = ProfileConfigPath();
    if (path.isEmpty() || path == blockedProfilePath || !ProtectLegacyCopies(path)) {
        blog(LOG_ERROR, TAG "Profile configuration save blocked; check file ownership, permissions and load errors.");
        return false;
    }
    try {
        if (WritePrivateConfigFile(path, SaveMultiOutputConfig(GlobalMultiOutputConfig())))
            return true;
    } catch (const std::exception&) {
        // Do not log serializer exceptions which may contain configuration data.
    }
    blog(LOG_ERROR, TAG "Private profile configuration save failed.");
    return false;
}

bool LoadMultiOutputConfig()
{
    const auto path = ProfileConfigPath();
    if (path.isEmpty())
        return false;
    // Fail closed: a failed load must not be replaced by an empty config on
    // the next autosave. Restart/reload after repairing the original file.
    blockedProfilePath = path;
    if (!ProtectLegacyCopies(path)) {
        blog(LOG_ERROR, TAG "Could not secure legacy configuration copies; saving blocked.");
        return false;
    }
    std::string content;
#ifdef Q_OS_UNIX
    const auto result = private_config::Read(QFile::encodeName(path).toStdString(), content);
    if (result == private_config::Result::Missing) {
        blockedProfilePath.clear();
        return false;
    }
    if (result != private_config::Result::Ok) {
        blog(LOG_ERROR, TAG "Could not read private profile configuration; saving blocked.");
        return false;
    }
#else
    QFile file(path);
    if (!file.exists()) {
        blockedProfilePath.clear();
        return false;
    }
    if (!file.open(QIODevice::ReadOnly))
        return false;
    content = file.readAll().toStdString();
    if (file.error() != QFileDevice::NoError)
        return false;
#endif
    auto config = DeserializeMultiOutputConfig(content);
    if (!config) {
        blog(LOG_ERROR, TAG "Invalid profile configuration; saving blocked.");
        return false;
    }
    GlobalMultiOutputConfig() = std::move(*config);
    blockedProfilePath.clear();
    return true;
}

bool IsProfileConfigSaveBlocked()
{
    const auto path = ProfileConfigPath();
    return !path.isEmpty() && path == blockedProfilePath;
}


template<class T>
static bool has_id(T& container, const std::string& id) {
    for(auto& item: container) {
        if (item->id == id)
            return true;
    }
    return false;
}

OutputTargetConfigPtr MultiOutputConfig::FindTarget(const std::string& id) const {
    for (const auto& target : targets) {
        if (target && target->id == id)
            return target;
    }
    return nullptr;
}

VideoEncoderConfigPtr MultiOutputConfig::FindVideoConfig(const std::string& id) const {
    for (const auto& config : videoConfig) {
        if (config && config->id == id)
            return config;
    }
    return nullptr;
}

AudioEncoderConfigPtr MultiOutputConfig::FindAudioConfig(const std::string& id) const {
    for (const auto& config : audioConfig) {
        if (config && config->id == id)
            return config;
    }
    return nullptr;
}

std::string MultiOutputConfig::GenerateId() const {
    static std::random_device rndgen;
    for(;;) {
        auto rndnum = rndgen();
        auto newid = std::to_string(rndnum);
        if (has_id(targets, newid))
            continue;
        if (has_id(audioConfig, newid))
            continue;
        if (has_id(videoConfig, newid))
            continue;
        return newid;
    }
}
