#pragma once

#include <windows.h>

#include <cwchar>
#include <cstring>
#include <array>
#include <climits>
#include <cstdint>
#include <optional>
#include <type_traits>

namespace leonidacord {

enum class GameplayState : unsigned {
    Unknown,
    OnFoot,
    Walking,
    Running,
    Driving,
    Passenger,
    Swimming,
    Motorcycling,
    Cycling,
    Boating,
    Flying,
    InAircraft,
    Loading,
    Cutscene,
    Skydiving,
    Diving,
    Climbing,
    Sprinting,
    Incapacitated,
    Count,
};

enum class Region : unsigned { Unknown, ViceCity, ViceBeachOrKeys, SouthCoast, PortGellhorn, Highlands, Count };
enum class Character : unsigned { Unknown, Jason, Lucia };
enum class GameplayVersion : unsigned { Legacy = 1, Current = 2, Rich = 4 };

constexpr int maxSpeedTenths = 0x7FE;

struct GameplayActivity {
    GameplayState state = GameplayState::Unknown;
    Region region = Region::Unknown;
    Character character = Character::Unknown;
    unsigned wantedStars = 0;
    unsigned policePursuers = UINT_MAX;
    bool missionActive = false;
    int speedTenths = -1;  // Tenths of a metre per second. -1 means unavailable.
    unsigned minuteOfDay = UINT_MAX;
    std::array<char, 64> locationName{};
    std::array<char, 48> weatherName{};
    std::array<char, 64> vehicleName{};
    std::array<char, 48> weaponName{};
    bool operator==(const GameplayActivity&) const = default;
};

// The rich version is a fixed-layout, versioned shared-memory packet. Text is UTF-8,
// bounded, and copied into the mapping; no process-local pointers cross it.
struct GameplaySnapshot {
    std::uint32_t version = static_cast<std::uint32_t>(GameplayVersion::Rich);
    std::uint32_t size = 0;
    volatile LONG64 sequence = 0;
    ULONGLONG sampledAt = 0;
    GameplayActivity activity{};
};

static_assert(std::is_trivially_copyable_v<GameplayActivity>);
static_assert(std::is_trivially_copyable_v<GameplaySnapshot>);

inline void gameplayMappingName(wchar_t (&name)[64], DWORD runnerPid, GameplayVersion version) {
    std::swprintf(name, 64, L"Local\\LeonidaCord-Gameplay-v%u-%lu", static_cast<unsigned>(version), runnerPid);
}

inline LONG64 packGameplay(GameplayActivity activity, ULONGLONG sampledAt, GameplayVersion version) {
    const auto region = static_cast<unsigned>(activity.region);
    if (version == GameplayVersion::Legacy) {
        switch (activity.state) {
        case GameplayState::Sprinting: activity.state = GameplayState::Running; break;
        case GameplayState::Diving: activity.state = GameplayState::Swimming; break;
        case GameplayState::Climbing: activity.state = GameplayState::OnFoot; break;
        case GameplayState::Skydiving:
        case GameplayState::Incapacitated: return 0;
        default: break;
        }
        const auto state = static_cast<unsigned>(activity.state);
        return static_cast<LONG64>((sampledAt << 8) | (region << 4) | state);
    }

    // Keep the entire snapshot atomic. The high 40 bits hold monotonic milliseconds.
    static_assert(static_cast<unsigned>(GameplayState::Count) <= 32);
    static_assert(static_cast<unsigned>(Region::Count) <= 8);
    const auto state = static_cast<unsigned>(activity.state);
    const auto character = static_cast<unsigned>(activity.character);
    const auto speed = static_cast<unsigned>(activity.speedTenths + 1);
    return static_cast<LONG64>((sampledAt << 24) | (static_cast<ULONGLONG>(speed) << 13) |
                               (activity.wantedStars << 10) | (character << 8) | (region << 5) | state);
}

inline std::optional<GameplayActivity> readGameplay(volatile LONG64* sample, GameplayVersion version) {
    if (!sample) {
        return std::nullopt;
    }
    const auto value = static_cast<ULONGLONG>(InterlockedCompareExchange64(sample, 0, 0));
    const bool legacy = version == GameplayVersion::Legacy;
    const auto elapsed = GetTickCount64() - (value >> (legacy ? 8 : 24));
    constexpr ULONGLONG currentTimeMask = (1ULL << 40) - 1;
    if (!value || (legacy ? elapsed : elapsed & currentTimeMask) > 5000) {
        return std::nullopt;
    }
    if (legacy) {
        GameplayActivity activity{};
        activity.state = static_cast<GameplayState>(value & 0xF);
        activity.region = static_cast<Region>((value >> 4) & 0xF);
        return activity;
    }
    GameplayActivity activity{};
    activity.state = static_cast<GameplayState>(value & 0x1F);
    activity.region = static_cast<Region>((value >> 5) & 0x7);
    activity.character = static_cast<Character>((value >> 8) & 0x3);
    activity.wantedStars = static_cast<unsigned>((value >> 10) & 0x7);
    activity.speedTenths = static_cast<int>((value >> 13) & 0x7FF) - 1;
    return activity;
}

inline void writeGameplay(GameplaySnapshot* snapshot, const GameplayActivity& activity, ULONGLONG sampledAt) {
    if (!snapshot) return;
    auto sequence = InterlockedCompareExchange64(&snapshot->sequence, 0, 0);
    if (sequence & 1) ++sequence;
    InterlockedExchange64(&snapshot->sequence, sequence + 1);
    snapshot->version = static_cast<std::uint32_t>(GameplayVersion::Rich);
    snapshot->size = static_cast<std::uint32_t>(sizeof(GameplaySnapshot));
    snapshot->sampledAt = sampledAt;
    snapshot->activity = activity;
    MemoryBarrier();
    InterlockedExchange64(&snapshot->sequence, sequence + 2);
}

inline std::optional<GameplayActivity> readGameplay(const GameplaySnapshot* snapshot) {
    if (!snapshot || snapshot->version != static_cast<std::uint32_t>(GameplayVersion::Rich) ||
        snapshot->size < sizeof(GameplaySnapshot)) return std::nullopt;
    GameplayActivity activity;
    ULONGLONG sampledAt = 0;
    for (int attempt = 0; attempt < 3; ++attempt) {
        const auto before = InterlockedCompareExchange64(const_cast<volatile LONG64*>(&snapshot->sequence), 0, 0);
        if (before & 1) continue;
        sampledAt = snapshot->sampledAt;
        std::memcpy(&activity, &snapshot->activity, sizeof(activity));
        MemoryBarrier();
        const auto after = InterlockedCompareExchange64(const_cast<volatile LONG64*>(&snapshot->sequence), 0, 0);
        if (before == after) {
            const auto elapsed = GetTickCount64() - sampledAt;
            if (sampledAt && elapsed <= 5000) return activity;
            return std::nullopt;
        }
    }
    return std::nullopt;
}

}  // namespace leonidacord
