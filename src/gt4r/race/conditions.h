#pragma once

// Ours: a race's conditions beside the consumption rates (race/consumption.h): the time of day on a daytime course, the
// clock's speed and the players' fuel at the start. Stored in config.ini sections beside the rates: [arcade], [races],
// and [event.<race code>] for one Gran Turismo event.

#include "base/config.h"
#include "gt4r/race/time_of_day.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <map>
#include <optional>
#include <string>

namespace gt4r::race {

struct Conditions {
    int time = 0, speed = 0; // time_name, speed_name
    int fuel_load = 0;       // percent of the tank; 0: as the car's settings say
    static constexpr int loads[] = {0, 100, 75, 50, 25, 10};
    static constexpr const char* load_labels[] = {"Car setting", "100%", "75%", "50%", "25%", "10%"};
    static constexpr int load_count = 6;

    void store(gt3r::IniDocument& config, const std::string& section) const {
        config.set(section, "time_of_day", time_key(time));
        config.set(section, "time_speed", std::to_string(int(speed_value(speed))));
        config.set(section, "fuel_load", std::to_string(fuel_load));
    }
    static int load_index(int percent) {
        for (int i = 0; i < load_count; ++i) if (loads[i] == percent) return i;
        return 0;
    }
    // The start hour (-1: the course's own light). A moving clock from the course's own starts at midday.
    float hour() const { return time > 0 ? time_hour(time) : speed > 0 ? 12.0f : -1.0f; }
    float clock() const { return speed_value(speed); }
    // The starting litres of a tank (0: not chosen).
    int litres(int tank) const {
        return fuel_load && tank > 0 ? std::clamp(int(std::lround(float(tank) * float(fuel_load) / 100.0f)), 1, 255) : 0;
    }
    // `section`'s choices, each key it lacks from `fallback`.
    static Conditions load(const gt3r::IniDocument& config, const std::string& section, const std::string& fallback = {}) {
        const auto get = [&](const char* key) {
            auto v = config.get(section, key);
            if (!v && !fallback.empty()) v = config.get(fallback, key);
            return v.value_or("");
        };
        Conditions c;
        const std::string time = get("time_of_day"), speed = get("time_speed");
        for (int i = 0; i < kTimeCount; ++i)
            if (time == time_key(i)) c.time = i;
        for (int i = 0; i < kSpeedCount; ++i)
            if (speed == std::to_string(int(speed_value(i)))) c.speed = i;
        c.fuel_load = loads[load_index(std::atoi(get("fuel_load").c_str()))];
        return c;
    }
    bool operator==(const Conditions&) const = default;
};

// The keys of a race's rates and conditions.
inline constexpr const char* kRaceKeys[] = {"tire_wear_rate", "fuel_consumption_rate", "time_of_day", "time_speed", "fuel_load"};

// The config section of a Gran Turismo event's own settings. A course's Practice ("freerun"), Track Meet ("practice") and
// Photo Drive ("photo_drive") are events too; the Event Synthesizer's rows (two cars, long) are one.
inline std::string event_section(const std::string& race) {
    return race.empty() ? std::string() : "event." + (race.rfind("eventgen", 0) == 0 ? std::string("eventgen_0000") : race);
}

// A Gran Turismo event's settings as one section "event": each key from the player's own for the event ([`own`]), else
// the event's author (`authored`, a mod event's), else the mode's ([races]).
inline gt3r::IniDocument event_conditions(const gt3r::IniDocument& config, const std::string& own,
                                          const std::map<std::string, std::string>& authored) {
    gt3r::IniDocument out;
    for (const char* key : kRaceKeys) {
        std::optional<std::string> value = own.empty() ? std::nullopt : config.get(own, key);
        if (const auto a = authored.find(key); !value && a != authored.end()) value = a->second;
        if (!value) value = config.get("races", key);
        if (value) out.set("event", key, *value);
    }
    return out;
}

} // namespace gt4r::race
