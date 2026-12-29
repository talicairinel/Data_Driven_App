#pragma once
#include "ofMain.h"
#include "WeatherData.h"

// Talks to weatherapi.com. Requests are asynchronous (ofLoadURLAsync) so the
// GUI never freezes; results come back through two events.
class WeatherService {
public:
    // Fired when a forecast was received and parsed successfully.
    ofEvent<WeatherData> weatherReceived;
    // Fired with a user-friendly message when anything goes wrong.
    ofEvent<std::string> errorReceived;

    void setup(const std::string & apiKeyFile);
    void update();                                  // call every frame (timeout check)
    void requestForecast(const std::string & query);

    bool isBusy() const { return busy; }
    bool hasApiKey() const { return !apiKey.empty(); }

    static std::string urlEncode(const std::string & raw);
    static std::string trim(const std::string & s);

private:
    void urlResponse(ofHttpResponse & response);
    std::string messageForApiError(int httpStatus, int apiCode, const std::string & apiMessage) const;
    void fail(const std::string & message);

    std::string apiKey;
    bool busy = false;
    int requestCounter = 0;
    std::string currentRequestName;     // name of the request we are waiting for
    float requestStartedAt = 0;
    const float timeoutSeconds = 10.0f;
};
