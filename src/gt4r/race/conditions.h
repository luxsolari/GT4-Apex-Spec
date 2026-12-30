#pragma once

// Ours: a race's conditions beside the consumption rates (race/consumption.h): the time of day on a daytime course, the
// clock's speed and the players' fuel at the start. Stored in config.ini sections beside the rates: [arcade], [races],
// and [event.<race code>] for one Gran Turismo event.

#include "base/config.h"
#include "gt4r/race/time_of_day.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <string>

namespace gt4r::race {

struct Conditions {
    int time = 0, speed = 0; // time_name, speed_name
    int fuel_load = 0;       // percent of the tank; 0: as the car's settings say
    static constexpr int loads[] = {0, 100, 75, 50, 25, 10};
    static constexpr const char* load_labels[] = {"Car setting", "100%", "75%", "50%", "25%", "10%"};
    static constexpr int load_count = 6;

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

} // namespace gt4r::race
