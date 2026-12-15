#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include "presence_settings.h"

#include <charconv>
#include <cmath>
#include <algorithm>
#include <cstring>
#include <format>
#include <fstream>
#include <initializer_list>
#include <iterator>
#include <map>
#include <string_view>
#include <utility>

namespace leonidacord {
namespace {

using Ini = std::map<std::string, std::string, std::less<>>;
using Replacement = std::pair<std::string_view, std::string_view>;

constexpr std::array<Replacement, static_cast<unsigned>(GameplayState::Count)> movementDefaults{{
    {"", ""},
    {"label_on_foot", "On foot"},
    {"label_walking", "Walking"},
    {"label_running", "Running"},
    {"label_driving", "Driving"},
    {"label_passenger", "Riding as a passenger"},
    {"label_swimming", "Swimming"},
    {"label_motorcycling", "Riding a motorcycle"},
    {"label_cycling", "Cycling"},
    {"label_boating", "Boating"},
    {"label_flying", "Flying"},
    {"label_grounded_aircraft", "In an aircraft"},
    {"label_loading", "Loading"},
    {"label_cutscene", "In a cutscene"},
    {"label_skydiving", "Skydiving"},
    {"label_diving", "Diving underwater"},
    {"label_climbing", "Climbing"},
    {"label_sprinting", "Sprinting"},
    {"label_incapacitated", "Incapacitated"},
}};

constexpr std::array<Replacement, static_cast<unsigned>(Region::Count)> locationDefaults{{
    {"", ""},
    {"location_vice_city", "in Vice City"},
    {"location_vice_beach_keys", "near Vice Beach / the Keys"},
    {"location_south_coast", "on the South Coast"},
    {"location_port_gellhorn", "in Port Gellhorn"},
    {"location_highlands", "in the Leonida Highlands"},
}};

std::string_view trim(std::string_view text) {
    constexpr std::string_view whitespace = " \t\r";
    const auto first = text.find_first_not_of(whitespace);
    return first == std::string_view::npos ? std::string_view{}
        : text.substr(first, text.find_last_not_of(whitespace) - first + 1);
}

Ini readIni(const std::filesystem::path& path, std::ostream& warnings) {
    std::ifstream input(path, std::ios::binary);
    const std::string contents{std::istreambuf_iterator<char>(input), {}};
    if (contents.find('\0') != std::string::npos) {
        warnings << "Save leonidacord.ini as UTF-8. Using the default settings.\n";
        return {};
    }
    std::string_view remaining(contents);
    if (remaining.starts_with("\xEF\xBB\xBF")) {
        remaining.remove_prefix(3);
    }

    Ini entries;
    while (!remaining.empty()) {
        const auto newline = remaining.find_first_of("\r\n");
        auto line = remaining.substr(0, newline);
        remaining.remove_prefix(newline == std::string_view::npos ? remaining.size() : newline + 1);
        line = line.substr(0, line.find_first_of(";#"));
        const auto separator = line.find('=');
        if (separator != std::string_view::npos) {
            const auto key = trim(line.substr(0, separator));
            if (!key.empty()) {
                entries[std::string(key)] = trim(line.substr(separator + 1));
            }
        }
    }
    return entries;
}

bool validUtf8(std::string_view value) {
    return value.empty() || (value.find('\0') == std::string_view::npos &&
        MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, value.data(),
                            static_cast<int>(value.size()), nullptr, 0) > 0);
}

std::string substitute(std::string_view pattern, std::initializer_list<Replacement> replacements) {
    std::string result;
    for (auto open = pattern.find('{'); open != std::string_view::npos; open = pattern.find('{')) {
        const auto close = pattern.find('}', open + 1);
        if (close == std::string_view::npos) {
            break;
        }
        result += pattern.substr(0, open);
        const auto token = pattern.substr(open, close - open + 1);
        auto replacement = token;
        for (const auto& [key, value] : replacements) {
            if (token == key) {
                replacement = value;
                break;
            }
        }
        result += replacement;
        pattern.remove_prefix(close + 1);
    }
    result += pattern;
    return std::string(trim(result));
}

} 

PresenceSettings readPresenceSettings(const std::filesystem::path& path, std::ostream& warnings) {
    const auto entries = readIni(path, warnings);
    const auto invalid = [&](std::string_view key, std::string_view fallback) {
        warnings << "Invalid " << key << " in leonidacord.ini. Using " << fallback << ".\n";
    };
    const auto setting = [&](std::string_view key, std::string_view fallback) -> std::string_view {
        if (const auto found = entries.find(key); found != entries.end()) {
            if (validUtf8(found->second)) {
                return found->second;
            }
            invalid(key, "the default");
        }
        return fallback;
    };
    const auto toggle = [&](std::string_view key, bool fallback) {
        const auto defaultValue = fallback ? "on" : "off";
        const auto value = setting(key, defaultValue);
        if (value == "on" || value == "off") {
            return value == "on";
        }
        invalid(key, defaultValue);
        return fallback;
    };
    const auto number = [&](std::string_view key, int fallback, int low, int high) {
        const auto defaultValue = std::to_string(fallback);
        const auto value = setting(key, defaultValue);
        int parsed = 0;
        const auto end = value.data() + value.size();
        const auto [position, error] = std::from_chars(value.data(), end, parsed);
        if (error == std::errc{} && position == end && parsed >= low && parsed <= high) {
            return parsed;
        }
        invalid(key, defaultValue);
        return fallback;
    };

    auto image = setting("image", "cover");
    if (image != "cover" && image != "cover2" && image != "off") {
        invalid("image", "cover");
        image = "cover";
    }
    const auto unit = setting("speed_unit", "mph");
    if (unit != "mph" && unit != "kmh") {
        invalid("speed_unit", "mph");
    }

    PresenceSettings settings{
        .artworkKey = std::string(image == "off" ? std::string_view{} : image),
        .gameProfile = toggle("game_profile", false),
        .timer = toggle("timer", true),
        .gameplayText = toggle("text", false),
        .showLocation = toggle("show_location", true),
        .showWanted = toggle("show_wanted", true),
        .showCharacter = toggle("show_character", true),
        .showSpeed = toggle("show_speed", true),
        .showTime = toggle("show_time", true),
        .showWeather = toggle("show_weather", true),
        .showVehicle = toggle("show_vehicle", true),
        .showWeapon = toggle("show_weapon", true),
        .showMission = toggle("show_mission", true),
        .showPursuers = toggle("show_pursuers", true),
        .metricSpeed = unit == "kmh",
        .speedMinimum = number("speed_min", 5, 0, 100),
        .speedStep = number("speed_step", 5, 1, 25),
        .detailsFormat = std::string(setting("details_format", "{activity}{location}")),
        .stateFormat = std::string(setting("state_format", "{context}")),
        .contextSeparator = std::string(setting("context_separator", "|")),
        .speedFormat = std::string(setting("speed_format", "{activity} at {speed} {unit}")),
        .cruisingLabel = std::string(setting("label_cruising", "Cruising")),
        .wantedLabel = std::string(setting("label_wanted", "Wanted · {stars} stars")),
        .wantedSingularLabel = std::string(setting("label_wanted_one", "Wanted · {stars} star")),
        .missionLabel = std::string(setting("label_mission", "On a mission")),
        .pursuersLabel = std::string(setting("label_pursuers", "Pursued by {count} units")),
        .characterLabel = std::string(setting("label_character", "Playing as {character}")),
    };
    for (std::size_t i = 1; i < movementDefaults.size(); ++i) {
        const auto [key, value] = movementDefaults[i];
        settings.movementLabels[i] = setting(key, value);
    }
    for (std::size_t i = 1; i < locationDefaults.size(); ++i) {
        const auto [key, value] = locationDefaults[i];
        settings.locations[i] = setting(key, value);
    }
    return settings;
}

GameplayText formatGameplay(const GameplayActivity& activity, const PresenceSettings& settings) {
    if (!settings.gameplayText) {
        return {};
    }
    const auto movement = static_cast<unsigned>(activity.state);
    const auto region = static_cast<unsigned>(activity.region);
    const bool transition = activity.state == GameplayState::Loading || activity.state == GameplayState::Cutscene ||
                            activity.state == GameplayState::Incapacitated;
    std::string label = movement < settings.movementLabels.size() ? settings.movementLabels[movement] : "";
    std::string location;
    std::string wanted;
    std::string character;
    std::string speed;
    std::string clock;
    std::string weather;
    std::string vehicle;
    std::string weapon;
    std::string mission;
    std::string pursuers;
    const auto text = [](const auto& buffer) {
        return std::string(buffer.begin(), std::find(buffer.begin(), buffer.end(), '\0'));
    };
    const auto unit = settings.metricSpeed ? "km/h" : "mph";

    if (!transition) {
        if (settings.showSpeed && activity.speedTenths > 0) {
            const auto converted = (activity.speedTenths / 10.0) * (settings.metricSpeed ? 3.6 : 2.236936292);
            const auto rounded = std::lround(converted / settings.speedStep) * settings.speedStep;
            if (converted >= settings.speedMinimum && rounded > 0) {
                speed = std::to_string(rounded);
                if (!label.empty() && !settings.speedFormat.empty()) {
                    auto speedLabel = std::string_view(label);
                    if (activity.state == GameplayState::Driving && !settings.cruisingLabel.empty()) {
                        speedLabel = settings.cruisingLabel;
                    }
                    label = substitute(settings.speedFormat, {
                        {"{activity}", speedLabel}, {"{speed}", speed}, {"{unit}", unit}
                    });
                }
            }
        }
        const auto place = text(activity.locationName);
        if (settings.showLocation && !place.empty()) {
            location = " near " + place;
        } else if (settings.showLocation && region < settings.locations.size() && !settings.locations[region].empty()) {
            location = " " + settings.locations[region];
        }
        if (settings.showWanted && activity.wantedStars > 0 && activity.wantedStars <= 6) {
            const auto stars = std::to_string(activity.wantedStars);
            const auto& pattern = activity.wantedStars == 1 ? settings.wantedSingularLabel : settings.wantedLabel;
            wanted = substitute(pattern, {{"{stars}", stars}});
        }
        if (settings.showCharacter) {
            const auto identity = activity.character == Character::Jason ? "Jason"
                : activity.character == Character::Lucia ? "Lucia" : "";
            if (*identity) {
                character = substitute(settings.characterLabel, {{"{character}", identity}});
            }
        }
        if (settings.showTime && activity.minuteOfDay < 24 * 60) {
            clock = std::format("{:02}:{:02}", activity.minuteOfDay / 60, activity.minuteOfDay % 60);
        }
        if (settings.showWeather) weather = text(activity.weatherName);
        if (settings.showVehicle) vehicle = text(activity.vehicleName);
        if (settings.showWeapon) weapon = text(activity.weaponName);
        if (settings.showMission && activity.missionActive) mission = settings.missionLabel;
        if (settings.showPursuers && activity.wantedStars > 0 && activity.policePursuers != UINT_MAX &&
            activity.policePursuers > 0) {
            pursuers = substitute(settings.pursuersLabel, {{"{count}", std::to_string(activity.policePursuers)}});
        }
    }

    if (label.empty() && location.empty() && wanted.empty() && character.empty() && speed.empty() &&
        clock.empty() && weather.empty() && vehicle.empty() && weapon.empty() && mission.empty() && pursuers.empty()) {
        return {};
    }
    std::string context;
    const auto appendContext = [&](const std::string& value) {
        if (value.empty()) return;
        if (!context.empty()) context += settings.contextSeparator.empty() ? " " : " " + settings.contextSeparator + " ";
        context += value;
    };
    appendContext(character);
    appendContext(wanted);
    appendContext(clock);
    appendContext(weather);
    appendContext(vehicle);
    appendContext(weapon);
    appendContext(mission);
    appendContext(pursuers);
    const auto render = [&](std::string_view format) {
        return substitute(format, {{"{activity}", label}, {"{location}", location}, {"{wanted}", wanted},
                                   {"{character}", character}, {"{context}", context}, {"{speed}", speed},
                                   {"{unit}", speed.empty() ? "" : unit}, {"{clock}", clock},
                                   {"{weather}", weather}, {"{vehicle}", vehicle}, {"{weapon}", weapon},
                                   {"{mission}", mission}, {"{pursuers}", pursuers}});
    };
    return {render(settings.detailsFormat), render(settings.stateFormat)};
}

} 
