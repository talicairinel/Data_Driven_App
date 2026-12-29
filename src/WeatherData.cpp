#include "WeatherData.h"

// Reads json[key] as the requested type, or returns fallback if it is
// missing / null / the wrong type. Keeps parse() free of repeated checks.
template <typename T>
static T getOr(const ofJson & json, const std::string & key, T fallback) {
    if (!json.is_object() || !json.contains(key) || json[key].is_null()) return fallback;
    try {
        return json[key].get<T>();
    } catch (const std::exception &) {
        return fallback;
    }
}

bool WeatherData::parse(const ofJson & json, std::string & errorOut) {
    if (!json.is_object() || !json.contains("location") || !json.contains("current")) {
        errorOut = "The weather service returned an unexpected response.";
        return false;
    }

    const ofJson & loc = json["location"];
    const ofJson & cur = json["current"];

    name = getOr<std::string>(loc, "name", "");
    region = getOr<std::string>(loc, "region", "");
    country = getOr<std::string>(loc, "country", "");
    localTime = getOr<std::string>(loc, "localtime", "");

    tempC = getOr<float>(cur, "temp_c", 0.f);
    tempF = getOr<float>(cur, "temp_f", 0.f);
    feelsC = getOr<float>(cur, "feelslike_c", 0.f);
    feelsF = getOr<float>(cur, "feelslike_f", 0.f);
    windKph = getOr<float>(cur, "wind_kph", 0.f);
    windMph = getOr<float>(cur, "wind_mph", 0.f);
    windDir = getOr<std::string>(cur, "wind_dir", "");
    humidity = getOr<int>(cur, "humidity", 0);
    pressureMb = getOr<float>(cur, "pressure_mb", 0.f);
    uv = getOr<float>(cur, "uv", 0.f);
    visKm = getOr<float>(cur, "vis_km", 0.f);
    precipMm = getOr<float>(cur, "precip_mm", 0.f);
    isDay = getOr<int>(cur, "is_day", 1) == 1;

    if (cur.contains("condition") && cur["condition"].is_object()) {
        conditionText = getOr<std::string>(cur["condition"], "text", "Unknown");
        iconUrl = getOr<std::string>(cur["condition"], "icon", "");
        conditionCode = getOr<int>(cur["condition"], "code", 1000);
    }

    // Forecast days (optional - the current weather is still useful without it)
    days.clear();
    if (json.contains("forecast") && json["forecast"].contains("forecastday")) {
        for (const auto & d : json["forecast"]["forecastday"]) {
            DayForecast day;
            day.date = getOr<std::string>(d, "date", "");

            if (d.contains("day")) {
                const ofJson & dd = d["day"];
                day.maxC = getOr<float>(dd, "maxtemp_c", 0.f);
                day.minC = getOr<float>(dd, "mintemp_c", 0.f);
                day.maxF = getOr<float>(dd, "maxtemp_f", 0.f);
                day.minF = getOr<float>(dd, "mintemp_f", 0.f);
                day.chanceOfRain = getOr<int>(dd, "daily_chance_of_rain", 0);
                if (dd.contains("condition")) {
                    day.conditionText = getOr<std::string>(dd["condition"], "text", "");
                    day.iconUrl = getOr<std::string>(dd["condition"], "icon", "");
                }
            }

            if (d.contains("hour") && d["hour"].is_array()) {
                for (const auto & h : d["hour"]) {
                    HourPoint hp;
                    hp.time = getOr<std::string>(h, "time", "");
                    hp.tempC = getOr<float>(h, "temp_c", 0.f);
                    hp.tempF = getOr<float>(h, "temp_f", 0.f);
                    day.hours.push_back(hp);
                }
            }
            days.push_back(day);
        }
    }
    return true;
}

std::string WeatherData::fullLocationName() const {
    std::string result = name;
    if (!region.empty() && region != name) result += ", " + region;
    if (!country.empty()) result += ", " + country;
    return result;
}

std::string WeatherData::subtitle() const {
    std::string result = region;
    if (!country.empty()) result += (result.empty() ? "" : ", ") + country;
    return result;
}
