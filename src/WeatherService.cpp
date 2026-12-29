#include "WeatherService.h"

void WeatherService::setup(const std::string & apiKeyFile) {
    // The key lives in bin/data/apikey.txt, which is git-ignored so it never
    // ends up in the public repository.
    ofBuffer buffer = ofBufferFromFile(apiKeyFile);
    // Keep only letters and digits. API keys are plain alphanumeric, and this
    // removes hidden characters that Windows editors can add (byte-order
    // marks, UTF-16 padding, quotes, newlines).
    apiKey.clear();
    for (unsigned char c : buffer.getText()) {
        if (std::isalnum(c)) apiKey += (char)c;
    }
    ofAddListener(ofURLResponseEvent(), this, &WeatherService::urlResponse);
}

void WeatherService::update() {
    // ofLoadURLAsync has no timeout of its own, so we add one.
    if (busy && ofGetElapsedTimef() - requestStartedAt > timeoutSeconds) {
        busy = false;
        currentRequestName = "";        // late responses will now be ignored
        fail("The request timed out. Check your internet connection and try again.");
    }
}

void WeatherService::requestForecast(const std::string & rawQuery) {
    std::string query = trim(rawQuery);

    // --- Input validation -------------------------------------------------
    if (query.empty()) {
        fail("Please type a city, postcode or place name first.");
        return;
    }
    if (!hasApiKey()) {
        fail("No API key found. Put your weatherapi.com key in bin/data/apikey.txt.");
        return;
    }
    if (busy) return;                   // ignore double clicks while loading

    std::string url = "https://api.weatherapi.com/v1/forecast.json?key=" + apiKey
        + "&q=" + urlEncode(query) + "&days=3&aqi=no&alerts=no";

    busy = true;
    requestStartedAt = ofGetElapsedTimef();
    currentRequestName = "weather-" + ofToString(++requestCounter);
    ofLoadURLAsync(url, currentRequestName);
}

void WeatherService::urlResponse(ofHttpResponse & response) {
    // The same global event is used for icons too, so only react to ours.
    // Each request gets a unique name, so late replies from a timed-out
    // request no longer match and are ignored.
    if (!busy || response.request.name != currentRequestName) return;

    busy = false;
    currentRequestName = "";

    // status -1 (or similar) means the request never reached the server
    if (response.status <= 0) {
        fail("Could not reach the weather service. Are you online?");
        return;
    }

    std::string body = response.data.getText();
    ofJson json = ofJson::parse(body, nullptr, false);       // false = do not throw
    if (json.is_discarded()) {
        fail("The weather service sent data the app could not read.");
        return;
    }

    // weatherapi.com reports problems as {"error":{"code":..,"message":..}}
    if (json.is_object() && json.contains("error")) {
        int apiCode = json["error"].value("code", 0);
        std::string apiMessage = json["error"].value("message", "");
        fail(messageForApiError(response.status, apiCode, apiMessage));
        return;
    }
    if (response.status != 200) {
        fail("Unexpected response from the weather service (HTTP "
            + ofToString(response.status) + ").");
        return;
    }

    WeatherData data;
    std::string parseError;
    if (!data.parse(json, parseError)) {
        fail(parseError);
        return;
    }
    ofNotifyEvent(weatherReceived, data, this);
}

std::string WeatherService::messageForApiError(int httpStatus, int apiCode, const std::string & apiMessage) const {
    switch (apiCode) {
        case 1002:
        case 2006: return "The API key is missing or invalid. Check bin/data/apikey.txt.";
        case 1003: return "Please type a location first.";
        case 1005: return "The request was not valid. Try a different location.";
        case 1006: return "Location not found. Check the spelling or try a postcode.";
        case 2007: return "The API call limit for this key has been reached. Try again later.";
        case 2008: return "This API key has been disabled.";
        case 2009: return "This API key cannot access that data.";
        case 9999: return "The weather service had an internal error. Try again shortly.";
        default: break;
    }
    return "Weather service error (HTTP " + ofToString(httpStatus) + "): " + apiMessage;
}

void WeatherService::fail(const std::string & message) {
    std::string copy = message;
    ofNotifyEvent(errorReceived, copy, this);
}

// Percent-encodes everything except unreserved characters so that places such
// as "New York" or "Zürich" survive being placed in a URL.
std::string WeatherService::urlEncode(const std::string & raw) {
    std::ostringstream out;
    for (unsigned char c : raw) {
        if (std::isalnum(c) || c == '-' || c == '_' || c == '.' || c == '~') {
            out << c;
        } else {
            out << '%' << std::uppercase << std::hex << std::setw(2) << std::setfill('0') << (int)c;
        }
    }
    return out.str();
}

std::string WeatherService::trim(const std::string & s) {
    size_t start = s.find_first_not_of(" \t\r\n");
    if (start == std::string::npos) return "";
    size_t end = s.find_last_not_of(" \t\r\n");
    return s.substr(start, end - start + 1);
}
