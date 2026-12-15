#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include "gameplay_activity.h"
#include "vise_catalog.hpp"

#include <vise_game.hpp>
#include <vise_story.hpp>

#include <cmath>
#include <algorithm>
#include <cstring>
#include <limits>

namespace {

using leonidacord::GameplayActivity;
using leonidacord::GameplayState;
using leonidacord::GameplayVersion;
using leonidacord::Character;
using leonidacord::Region;
using vise::game::NativeInvoker;
namespace natives = vise::natives;

template <std::size_t N>
void copyNativeText(std::array<char, N>& destination, const char* text) {
    destination.fill('\0');
    if (!text) return;
    auto length = std::min<std::size_t>(std::strlen(text), N - 1);
    while (length > 0 && (static_cast<unsigned char>(text[length]) & 0xC0u) == 0x80u) --length;
    std::memcpy(destination.data(), text, length);
}

constexpr std::uint32_t joaat(const char* text) {
    std::uint32_t hash = 0;
    for (; *text; ++text) {
        auto c = static_cast<unsigned char>(*text);
        if (c >= 'A' && c <= 'Z') c = static_cast<unsigned char>(c + ('a' - 'A'));
        hash += c; hash += hash << 10; hash ^= hash >> 6;
    }
    hash += hash << 3; hash ^= hash >> 11; hash += hash << 15;
    return hash;
}

const char* weatherLabel(std::uint32_t hash) {
    if (hash == joaat("EXTRASUNNY")) return "Sunny";
    if (hash == joaat("SUN")) return "Sun";
    if (hash == joaat("SUNNY")) return "Sunny";
    if (hash == joaat("CLEAR")) return "Clear";
    if (hash == joaat("CLOUDS")) return "Cloudy";
    if (hash == joaat("CLOUDY")) return "Cloudy";
    if (hash == joaat("SMOG")) return "Smoggy";
    if (hash == joaat("DRIZZLE")) return "Drizzle";
    if (hash == joaat("HAIL")) return "Hail";
    if (hash == joaat("FOGGY")) return "Foggy";
    if (hash == joaat("FOG")) return "Fog";
    if (hash == joaat("MISTY")) return "Misty";
    if (hash == joaat("OVERCAST")) return "Overcast";
    if (hash == joaat("RAIN")) return "Raining";
    if (hash == joaat("WIND")) return "Wind";
    if (hash == joaat("THUNDER")) return "Thunderstorm";
    if (hash == joaat("THUNDERSTORM")) return "Thunderstorm";
    if (hash == joaat("CLEARING")) return "Clearing";
    if (hash == joaat("SNOW")) return "Snowing";
    if (hash == joaat("BLIZZARD")) return "Blizzard";
    if (hash == joaat("SNOWLIGHT")) return "Light snow";
    if (hash == joaat("XMAS")) return "Snowing";
    if (hash == joaat("HALLOWEEN")) return "Spooky weather";
    return nullptr;
}

template <typename Native>
void sampleDisplayNames(Native native, vise::NativeHandle ped, GameplayActivity& activity) {
    if (const auto vehicle = native.try_call<bool>(natives::PED::IS_PED_IN_ANY_VEHICLE, ped, false, false, false);
        vehicle && *vehicle) {
        const auto handle = native.try_call<vise::NativeHandle>(natives::PED::GET_VEHICLE_PED_IS_USING, ped, false);
        if (handle && handle->valid()) {
            const auto model = native.try_call<std::uint64_t>(natives::ENTITY::GET_ENTITY_MODEL, *handle);
            if (model) {
                const auto found = std::find_if(leonidacord::vise_data::vehicles.begin(),
                    leonidacord::vise_data::vehicles.end(), [model](const auto& entry) {
                        return entry.modelHash == *model;
                    });
                if (found != leonidacord::vise_data::vehicles.end()) {
                    copyNativeText(activity.vehicleName, found->name);
                }
            }
        }
    }
    const auto weapon = native.try_call<std::uint32_t>(natives::WEAPON::GET_SELECTED_PED_WEAPON, ped);
    if (weapon && *weapon) {
        const auto found = std::find_if(leonidacord::vise_data::weapons.begin(),
            leonidacord::vise_data::weapons.end(), [weapon](const auto& entry) {
                return entry.hash == *weapon;
            });
        if (found != leonidacord::vise_data::weapons.end()) {
            copyNativeText(activity.weaponName, found->name);
        }
    }
}

void sampleNearestPoi(vise::Vec3 coords, GameplayActivity& activity) {
    const auto [x, y, z] = coords;
    if (!std::isfinite(x) || !std::isfinite(y) || !std::isfinite(z) ||
        x < -10156.0f || x > 4712.0f || y < -8574.0f || y > 10742.0f) return;
    double best = std::numeric_limits<double>::max();
    const char* name = nullptr;
    for (const auto& poi : leonidacord::vise_data::pois) {
        const auto dx = static_cast<double>(poi.x) - x;
        const auto dy = static_cast<double>(poi.y) - y;
        const auto dz = (static_cast<double>(poi.z) - z) * 0.25;
        const auto distance = dx * dx + dy * dy + dz * dz;
        if (distance < best) {
            best = distance;
            name = poi.name;
        }
    }
    copyNativeText(activity.locationName, name);
}

// GTA VI 1.0.2.1 eVehicleClass table.
enum class VehicleClass : std::int32_t {
    Motorcycle = 8,
    Bicycle = 13,
    Boat = 14,
    Helicopter = 15,
    Plane = 16,
};

vise_handle_t tick{};
ULONGLONG nextSample = 0;
wchar_t mappingName[64]{};
wchar_t legacyMappingName[64]{};
wchar_t richMappingName[64]{};

Region findRegion(vise::Vec3 position) {
    const auto [x, y, z] = position;
    if (!(x >= -10156.0f && x <= 4712.0f && y >= -8574.0f && y <= 10742.0f) ||
        !std::isfinite(z) || (x == 0.0f && y == 0.0f && z == 0.0f)) {
        return Region::Unknown;
    }
    if ((y <= -4500.0f && x >= -4500.0f) || (x >= 0.0f && y >= -4500.0f && y <= 2500.0f)) {
        return Region::ViceBeachOrKeys;
    }
    if (y < -2200.0f) {
        return Region::SouthCoast;
    }
    if (x <= -5600.0f) {
        return Region::PortGellhorn;
    }
    return y >= 2400.0f ? Region::Highlands : Region::ViceCity;
}

GameplayState findDrivingState(NativeInvoker native, vise::NativeHandle vehicle) {
    const auto vehicleClass = native.try_call<std::int32_t>(natives::VEHICLE::GET_VEHICLE_CLASS, vehicle);
    switch (static_cast<VehicleClass>(vehicleClass.value_or(-1))) {
    case VehicleClass::Motorcycle: return GameplayState::Motorcycling;
    case VehicleClass::Bicycle: return GameplayState::Cycling;
    case VehicleClass::Boat: return GameplayState::Boating;
    case VehicleClass::Helicopter:
    case VehicleClass::Plane:
        return native.call<bool>(natives::ENTITY::IS_ENTITY_IN_AIR, vehicle)
            ? GameplayState::Flying : GameplayState::InAircraft;
    default: return GameplayState::Driving;
    }
}

void sampleMovement(NativeInvoker native, vise::NativeHandle ped, GameplayActivity& activity) {
    const auto inVehicle = native.try_call<bool>(natives::PED::IS_PED_IN_ANY_VEHICLE,
                                                 ped, false, false, false);
    if (!inVehicle) {
        return;
    }
    if (*inVehicle) {
        const auto vehicle = native.call<vise::NativeHandle>(natives::PED::GET_VEHICLE_PED_IS_USING,
                                                             ped, false);
        if (!vehicle.valid()) {
            return;
        }
        const auto driver = native.try_call<vise::NativeHandle>(natives::VEHICLE::GET_PED_IN_VEHICLE_SEAT,
                                                                vehicle, std::int32_t{-1});
        if (driver) {
            activity.state = driver->lo == ped.lo && driver->hi == ped.hi
                ? findDrivingState(native, vehicle) : GameplayState::Passenger;
            const auto speed = native.try_call<float>(natives::ENTITY::GET_ENTITY_SPEED, vehicle);
            if (speed && *speed >= 0.0f && *speed <= leonidacord::maxSpeedTenths / 10.0f) {
                activity.speedTenths = static_cast<int>(std::lround(*speed * 10.0f));
            }
        }
    } else if (native.call<bool>(natives::PED::IS_PED_IN_PARACHUTE_FREE_FALL, ped)) {
        activity.state = GameplayState::Skydiving;
    } else if (native.call<bool>(natives::PED::IS_PED_SWIMMING_UNDER_WATER, ped)) {
        activity.state = GameplayState::Diving;
    } else if (native.call<bool>(natives::PED::IS_PED_SWIMMING, ped)) {
        activity.state = GameplayState::Swimming;
    } else if (native.call<bool>(natives::PED::IS_PED_CLIMBING, ped)) {
        activity.state = GameplayState::Climbing;
    } else if (native.call<bool>(natives::PED::IS_PED_ON_FOOT, ped)) {
        const auto speed = native.call<float>(natives::ENTITY::GET_ENTITY_SPEED, ped);
        if (native.call<bool>(natives::TASK::IS_PED_SPRINTING, ped)) {
            activity.state = GameplayState::Sprinting;
        } else if (speed >= 2.5f) {
            activity.state = GameplayState::Running;
        } else {
            activity.state = speed >= 0.3f ? GameplayState::Walking : GameplayState::OnFoot;
        }
    }
}

Character findCharacter(NativeInvoker native) {
    switch (native.call<std::uint32_t>(natives::PLAYER::_GET_PLAYER_CHARACTER_HASH, std::uint32_t{0})) {
    case 0x072B3FF4: return Character::Jason;
    case 0xD058819F: return Character::Lucia;
    default: return Character::Unknown;
    }
}

GameplayActivity sampleGameplay(const vise_host_api_v1* host) {
    const NativeInvoker native(host);
    if (native.call<bool>(natives::DLC::GET_IS_INITIAL_LOADING_SCREEN_ACTIVE) ||
        native.call<bool>(natives::DLC::GET_IS_LOADING_SCREEN_ACTIVE)) {
        return {GameplayState::Loading};
    }
    if (native.call<bool>(natives::ANIMSCENE::_IS_CUTSCENE_PLAYING)) {
        return {GameplayState::Cutscene};
    }
    if (!native.call<bool>(natives::CAMERA::IS_SCREEN_FADED_IN)) {
        return {};
    }
    const auto ped = native.call<vise::NativeHandle>(natives::PLAYER::PLAYER_PED_ID);
    if (!ped.valid() || !native.call<bool>(natives::ENTITY::DOES_ENTITY_EXIST, ped)) {
        return {};
    }
    if (native.call<bool>(natives::PED::IS_PED_DEAD_OR_DYING, ped, true)) {
        return {GameplayState::Incapacitated};
    }

    GameplayActivity activity;
    sampleMovement(native, ped, activity);
    activity.character = findCharacter(native);
    const auto stars = native.call<std::int32_t>(natives::PLAYER::GET_PLAYER_WANTED_LEVEL, std::int32_t{0});
    if (stars >= 1 && stars <= 6) {
        activity.wantedStars = static_cast<unsigned>(stars);
    }
    if (activity.state != GameplayState::Unknown) {
        if (const auto coords = native.try_call<vise::Vec3>(natives::ENTITY::GET_ENTITY_COORDS, ped, true)) {
            activity.region = findRegion(*coords);
        }
    }
    return activity;
}

void VISE_CALL onTick(void* user, double) {
    const auto now = GetTickCount64();
    if (now < nextSample) {
        return;
    }
    nextSample = now + 1000;

    auto richMapping = OpenFileMappingW(FILE_MAP_WRITE, FALSE, richMappingName);
    if (richMapping) {
        if (const auto view = MapViewOfFile(richMapping, FILE_MAP_WRITE, 0, 0, sizeof(leonidacord::GameplaySnapshot))) {
            auto activity = sampleGameplay(static_cast<const vise_host_api_v1*>(user));
            const NativeInvoker native(static_cast<const vise_host_api_v1*>(user));
            if (const auto missionActive = native.try_call<bool>(vise::story::mission_active_hash))
                activity.missionActive = *missionActive;
            const auto hours = native.try_call<std::int32_t>(natives::CLOCK::GET_CLOCK_HOURS);
            const auto minutes = native.try_call<std::int32_t>(natives::CLOCK::GET_CLOCK_MINUTES);
            if (hours && minutes && *hours >= 0 && *hours < 24 && *minutes >= 0 && *minutes < 60) {
                activity.minuteOfDay = static_cast<unsigned>(*hours * 60 + *minutes);
            }
            if (const auto weather = vise::game::World(native).weather_state()) {
                const auto weatherHash = weather->blend >= 0.5f ? weather->next_hash : weather->prev_hash;
                copyNativeText(activity.weatherName, weatherLabel(weatherHash));
            }
            if (activity.state != GameplayState::Loading && activity.state != GameplayState::Cutscene &&
                activity.state != GameplayState::Incapacitated && activity.state != GameplayState::Unknown) {
                const auto ped = native.try_call<vise::NativeHandle>(natives::PLAYER::PLAYER_PED_ID);
                if (ped && ped->valid()) {
                    if (activity.wantedStars > 0) {
                        if (const auto count = native.try_call<std::uint32_t>(natives::LAW::_GET_NUM_LAW_PURSUERS, *ped))
                            activity.policePursuers = *count;
                    }
                    sampleDisplayNames(native, *ped, activity);
                    if (const auto coords = native.try_call<vise::Vec3>(natives::ENTITY::GET_ENTITY_COORDS, *ped, true))
                        sampleNearestPoi(*coords, activity);
                }
            }
            leonidacord::writeGameplay(static_cast<leonidacord::GameplaySnapshot*>(view), activity, now);
            UnmapViewOfFile(view);
        }
        CloseHandle(richMapping);
        return;
    }

    auto version = GameplayVersion::Current;
    auto mapping = OpenFileMappingW(FILE_MAP_WRITE, FALSE, mappingName);
    if (!mapping) {
        version = GameplayVersion::Legacy;
        mapping = OpenFileMappingW(FILE_MAP_WRITE, FALSE, legacyMappingName);
    }
    if (!mapping) {
        return;
    }
    if (const auto view = MapViewOfFile(mapping, FILE_MAP_WRITE, 0, 0, sizeof(LONG64))) {
        const auto activity = sampleGameplay(static_cast<const vise_host_api_v1*>(user));
        InterlockedExchange64(static_cast<LONG64*>(view), leonidacord::packGameplay(activity, now, version));
        UnmapViewOfFile(view);
    }
    CloseHandle(mapping);
}

}  // namespace

VISE_PLUGIN_ENTRY(const vise_host_api_v1* host, vise_plugin_info_v1* info) {
    const vise::Host api(host);
    if (const auto status = api.check(); status != VISE_OK) {
        return status;
    }
    if (!host->unregister_tick || !host->invoke_native || !api.has_capability("script_tick")) {
        return VISE_ERR_NOT_SUPPORTED;
    }
    if (const auto status = vise::fill_info(info, "LeonidaCord", "1.0.4", "LeonidaCord"); status != VISE_OK) {
        return status;
    }
    leonidacord::gameplayMappingName(mappingName, GetCurrentProcessId(), GameplayVersion::Current);
    leonidacord::gameplayMappingName(legacyMappingName, GetCurrentProcessId(), GameplayVersion::Legacy);
    leonidacord::gameplayMappingName(richMappingName, GetCurrentProcessId(), GameplayVersion::Rich);
    nextSample = 0;
    return api.register_tick(onTick, const_cast<vise_host_api_v1*>(host), &tick);
}

VISE_PLUGIN_SHUTDOWN(const vise_host_api_v1* host) {
    vise::Host(host).unregister_tick(tick);
    tick = {};
}
