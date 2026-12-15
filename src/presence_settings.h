#pragma once

#include <iosfwd>
#include <filesystem>
#include <string>

#include "gameplay_activity.h"

#include <array>

namespace leonidacord {

struct PresenceSettings {
    std::string artworkKey;
    bool gameProfile;
    bool timer;
    bool gameplayText;
    bool showLocation;
    bool showWanted;
    bool showCharacter;
    bool showSpeed;
    bool showTime;
    bool showWeather;
    bool showVehicle;
    bool showWeapon;
    bool showMission;
    bool showPursuers;
    bool metricSpeed;
    int speedMinimum;
    int speedStep;
    std::string detailsFormat;
    std::string stateFormat;
    std::string contextSeparator;
    std::string speedFormat;
    std::string cruisingLabel;
    std::string wantedLabel;
    std::string wantedSingularLabel;
    std::string missionLabel;
    std::string pursuersLabel;
    std::string characterLabel;
    std::array<std::string, static_cast<unsigned>(GameplayState::Count)> movementLabels;
    std::array<std::string, static_cast<unsigned>(Region::Count)> locations;
};

struct GameplayText {
    std::string details;
    std::string state;
    bool operator==(const GameplayText&) const = default;
};

PresenceSettings readPresenceSettings(const std::filesystem::path& path, std::ostream& warnings);
GameplayText formatGameplay(const GameplayActivity& activity, const PresenceSettings& settings);

} 
