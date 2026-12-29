#pragma once
#include "ofMain.h"
#include "WeatherData.h"
#include "WeatherService.h"
#include "IconCache.h"
#include "TextBox.h"
#include "Button.h"

class ofApp : public ofBaseApp {
public:
    void setup() override;
    void update() override;
    void draw() override;

    void keyPressed(int key) override;
    void mouseMoved(int x, int y) override;
    void mousePressed(int x, int y, int button) override;

private:
    // --- Service callbacks ---
    void onWeatherReceived(WeatherData & data);
    void onError(std::string & message);

    // --- Actions ---
    void search(const std::string & query);
    void toggleUnits();
    void addRecentSearch(const std::string & place);
    void loadRecentSearches();
    void saveRecentSearches() const;

    // --- Drawing helpers ---
    void drawBackground() const;
    void drawSearchArea();
    void drawStatus();
    void drawCurrent();
    void drawDetailTile(const std::string & label, const std::string & value, float x, float y);
    void drawForecast();
    void drawHourlyGraph(float x, float y, float w, float h);
    void drawIcon(const std::string & iconUrl, float x, float y, float size);
    void drawCenteredText(ofTrueTypeFont & font, const std::string & text, float cx, float y);

    // --- Value helpers (respect the chosen unit) ---
    std::string temp(float c, float f) const;
    std::string fitText(ofTrueTypeFont & font, const std::string & text, float maxWidth) const;
    std::string dayName(const std::string & isoDate) const;

    // --- Data / services ---
    WeatherService service;
    IconCache icons;
    WeatherData weather;
    bool hasWeather = false;

    // --- UI state ---
    TextBox searchBox;
    Button searchButton;
    Button unitButton;
    std::vector<std::string> recentSearches;
    std::vector<ofRectangle> recentChipBounds;
    bool useCelsius = true;
    bool loading = false;
    std::string errorMessage;

    // --- Fonts ---
    ofTrueTypeFont fontSmall, fontMedium, fontLarge, fontHuge, fontBold;

    const int maxRecent = 5;
    const std::string recentFile = "recent.txt";
};
