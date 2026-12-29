#pragma once
#include "ofMain.h"

// One point on the hourly temperature graph.
struct HourPoint {
    std::string time;   // "2026-11-12 14:00"
    float tempC = 0;
    float tempF = 0;
};

// One day in the forecast.
struct DayForecast {
    std::string date;           // "2026-11-12"
    float maxC = 0, minC = 0;
    float maxF = 0, minF = 0;
    int chanceOfRain = 0;       // percent
    std::string conditionText;
    std::string iconUrl;
    std::vector<HourPoint> hours;
};

// Everything the GUI needs, parsed from one forecast.json response.
class WeatherData {
public:
    // Location
    std::string name, region, country, localTime;

    // Current conditions
    float tempC = 0, tempF = 0;
    float feelsC = 0, feelsF = 0;
    float windKph = 0, windMph = 0;
    std::string windDir;
    int humidity = 0;
    float pressureMb = 0;
    float uv = 0;
    float visKm = 0;
    float precipMm = 0;
    bool isDay = true;
    int conditionCode = 1000;
    std::string conditionText;
    std::string iconUrl;

    std::vector<DayForecast> days;

    // Fills this object from the API json. Returns false (and sets errorOut)
    // if a required field is missing or has the wrong type.
    bool parse(const ofJson & json, std::string & errorOut);

    // Human readable "London, England, United Kingdom".
    std::string fullLocationName() const;

    // Just "Region, Country" (used as a second line under the place name).
    std::string subtitle() const;
};
