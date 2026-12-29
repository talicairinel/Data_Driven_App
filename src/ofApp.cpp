#include "ofApp.h"

//--------------------------------------------------------------
void ofApp::setup() {
    ofSetFrameRate(60);
    ofSetVerticalSync(true);
    ofEnableAntiAliasing();

    fontSmall.load("DejaVuSans.ttf", 12);
    fontMedium.load("DejaVuSans.ttf", 16);
    fontLarge.load("DejaVuSans.ttf", 24);
    fontHuge.load("DejaVuSans-Bold.ttf", 64);
    fontBold.load("DejaVuSans-Bold.ttf", 16);

    searchBox.setup(ofRectangle(40, 40, 560, 48), "Search a city or postcode...", &fontMedium);
    searchButton.setup(ofRectangle(612, 40, 130, 48), "Search", &fontBold);
    unitButton.setup(ofRectangle(754, 40, 126, 48), "Show " + std::string("\xC2\xB0") + "F", &fontBold);
    unitButton.setColor(ofColor(90, 100, 120));

    service.setup("apikey.txt");
    icons.setup();
    ofAddListener(service.weatherReceived, this, &ofApp::onWeatherReceived);
    ofAddListener(service.errorReceived, this, &ofApp::onError);

    loadRecentSearches();

    if (!service.hasApiKey()) {
        errorMessage = "No API key found. Put your weatherapi.com key in bin/data/apikey.txt.";
    }
}

//--------------------------------------------------------------
void ofApp::update() {
    service.update();
}

//--------------------------------------------------------------
void ofApp::draw() {
    drawBackground();
    drawSearchArea();
    drawStatus();

    if (hasWeather) {
        drawCurrent();
        drawForecast();
    } else if (!loading && errorMessage.empty()) {
        ofSetColor(255, 220);
        drawCenteredText(fontLarge, "Search for a place to see the weather", ofGetWidth() / 2.f, 360);
        ofSetColor(255, 170);
        drawCenteredText(fontSmall, "Try: London, New York, 90210 or Tokyo", ofGetWidth() / 2.f, 395);
    }
}

//--------------------------------------------------------------
// Callbacks
//--------------------------------------------------------------
void ofApp::onWeatherReceived(WeatherData & data) {
    weather = data;
    hasWeather = true;
    loading = false;
    errorMessage.clear();
    addRecentSearch(weather.name);
}

void ofApp::onError(std::string & message) {
    loading = false;
    errorMessage = message;
    // Keep any previous weather on screen so one typo does not wipe the display
}

//--------------------------------------------------------------
// Actions
//--------------------------------------------------------------
void ofApp::search(const std::string & query) {
    if (service.isBusy()) return;
    errorMessage.clear();
    loading = !WeatherService::trim(query).empty() && service.hasApiKey();
    service.requestForecast(query);
}

void ofApp::toggleUnits() {
    useCelsius = !useCelsius;
    unitButton.setLabel(useCelsius ? "Show \xC2\xB0" "F" : "Show \xC2\xB0" "C");
}

void ofApp::addRecentSearch(const std::string & place) {
    if (place.empty()) return;
    // Remove an existing copy (case-insensitive) so the newest goes to the front
    recentSearches.erase(
        std::remove_if(recentSearches.begin(), recentSearches.end(),
            [&](const std::string & s) { return ofToLower(s) == ofToLower(place); }),
        recentSearches.end());
    recentSearches.insert(recentSearches.begin(), place);
    if ((int)recentSearches.size() > maxRecent) recentSearches.resize(maxRecent);
    saveRecentSearches();
}

void ofApp::loadRecentSearches() {
    ofBuffer buffer = ofBufferFromFile(recentFile);
    for (auto line : buffer.getLines()) {
        std::string place = WeatherService::trim(line);
        if (!place.empty() && (int)recentSearches.size() < maxRecent) {
            recentSearches.push_back(place);
        }
    }
}

void ofApp::saveRecentSearches() const {
    std::string content;
    for (const auto & place : recentSearches) content += place + "\n";
    ofBuffer buffer;
    buffer.set(content.c_str(), content.size());
    ofBufferToFile(recentFile, buffer);
}

//--------------------------------------------------------------
// Input
//--------------------------------------------------------------
void ofApp::keyPressed(int key) {
    if (key == OF_KEY_RETURN) {
        search(searchBox.getText());
        return;
    }
    searchBox.keyPressed(key);
}

void ofApp::mouseMoved(int x, int y) {
    searchButton.mouseMoved(x, y);
    unitButton.mouseMoved(x, y);
}

void ofApp::mousePressed(int x, int y, int button) {
    searchBox.mousePressed(x, y);

    if (searchButton.wasClicked(x, y)) {
        search(searchBox.getText());
    } else if (unitButton.wasClicked(x, y)) {
        toggleUnits();
    } else {
        // Recent-search chips
        for (size_t i = 0; i < recentChipBounds.size() && i < recentSearches.size(); i++) {
            if (recentChipBounds[i].inside(x, y)) {
                searchBox.setText(recentSearches[i]);
                search(recentSearches[i]);
                break;
            }
        }
    }
}

//--------------------------------------------------------------
// Drawing
//--------------------------------------------------------------
void ofApp::drawBackground() const {
    // Colour reflects the weather: blue by day, navy by night, grey for
    // rain/snow/fog/thunder (condition codes from weatherapi.com).
    ofColor top(70, 130, 210), bottom(130, 190, 240);

    if (hasWeather) {
        int c = weather.conditionCode;
        bool grey = c >= 1006;          // cloudy, overcast, fog, rain, snow, thunder
        if (!weather.isDay) {
            top = ofColor(15, 25, 60);
            bottom = ofColor(50, 60, 110);
        } else if (grey) {
            top = ofColor(90, 100, 120);
            bottom = ofColor(150, 160, 175);
        }
    }
    ofBackgroundGradient(bottom, top, OF_GRADIENT_LINEAR);
}

void ofApp::drawSearchArea() {
    searchBox.draw();
    searchButton.draw();
    unitButton.draw();

    // Recent searches as clickable chips
    recentChipBounds.clear();
    if (recentSearches.empty()) return;

    float x = 40, y = 102;
    ofSetColor(255, 200);
    fontSmall.drawString("Recent:", x, y + 17);
    x += fontSmall.stringWidth("Recent:") + 12;

    for (const auto & place : recentSearches) {
        float w = fontSmall.stringWidth(place) + 24;
        ofRectangle chip(x, y, w, 26);
        recentChipBounds.push_back(chip);

        ofSetColor(255, 60);
        ofDrawRectRounded(chip, 13);
        ofSetColor(255);
        fontSmall.drawString(place, x + 12, y + 18);
        x += w + 8;
    }
}

void ofApp::drawStatus() {
    float y = 150;
    if (loading) {
        // Simple spinner so the user knows something is happening
        float cx = 56, cy = y;
        for (int i = 0; i < 8; i++) {
            float angle = ofDegToRad(i * 45 + ofGetElapsedTimef() * 360);
            float alpha = ofMap(i, 0, 7, 60, 255);
            ofSetColor(255, alpha);
            ofDrawCircle(cx + cos(angle) * 9, cy + sin(angle) * 9, 2.5f);
        }
        ofSetColor(255);
        fontMedium.drawString("Fetching weather...", 78, y + 6);
    } else if (!errorMessage.empty()) {
        float w = ofGetWidth() - 80;
        ofSetColor(190, 40, 40, 230);
        ofDrawRectRounded(40, y - 18, w, 38, 8);
        ofSetColor(255);
        fontMedium.drawString("! " + errorMessage, 56, y + 6);
    }
}

void ofApp::drawCenteredText(ofTrueTypeFont & font, const std::string & text, float cx, float y) {
    font.drawString(text, cx - font.stringWidth(text) / 2, y);
}

void ofApp::drawIcon(const std::string & iconUrl, float x, float y, float size) {
    ofImage * img = icons.get(iconUrl);
    if (img != nullptr) {
        ofSetColor(255);
        img->draw(x, y, size, size);
    }
}

std::string ofApp::temp(float c, float f) const {
    float value = std::round(useCelsius ? c : f);
    if (value == 0) value = 0;          // turns -0 into 0 (avoids "-0\xC2\xB0")
    return ofToString(value, 0) + "\xC2\xB0";
}

// Shortens text with "..." until it fits within maxWidth pixels.
std::string ofApp::fitText(ofTrueTypeFont & font, const std::string & text, float maxWidth) const {
    if (font.stringWidth(text) <= maxWidth) return text;
    std::string result = text;
    while (!result.empty() && font.stringWidth(result + "...") > maxWidth) result.pop_back();
    return result + "...";
}

// "2026-11-12" -> "Thu"
std::string ofApp::dayName(const std::string & isoDate) const {
    std::tm tm = {};
    std::istringstream ss(isoDate);
    ss >> std::get_time(&tm, "%Y-%m-%d");
    if (ss.fail()) return isoDate;
    tm.tm_hour = 12;
    std::mktime(&tm);                   // fills tm_wday
    static const char * names[] = { "Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat" };
    return names[tm.tm_wday];
}

void ofApp::drawCurrent() {
    // Main card
    ofSetColor(0, 0, 0, 55);
    ofDrawRectRounded(40, 185, 840, 215, 16);

    // Place name, region/country and time are each cut to fit the left half of
    // the card so long names can never overlap the detail tiles.
    const float maxTextWidth = 310;
    ofSetColor(255);
    fontLarge.drawString(fitText(fontLarge, weather.name, maxTextWidth), 64, 222);
    ofSetColor(255, 200);
    fontSmall.drawString(fitText(fontSmall, weather.subtitle(), maxTextWidth), 64, 243);
    ofSetColor(255, 170);
    fontSmall.drawString("Local time " + weather.localTime, 64, 262);

    // Big temperature + icon + condition
    ofSetColor(255);
    fontHuge.drawString(temp(weather.tempC, weather.tempF), 64, 340);
    drawIcon(weather.iconUrl, 245, 272, 72);
    ofSetColor(255);
    fontMedium.drawString(weather.conditionText, 64, 367);
    ofSetColor(255, 200);
    fontSmall.drawString("Feels like " + temp(weather.feelsC, weather.feelsF), 64, 388);

    // Detail tiles (2 rows x 3)
    std::string wind = useCelsius
        ? ofToString(weather.windKph, 0) + " km/h " + weather.windDir
        : ofToString(weather.windMph, 0) + " mph " + weather.windDir;
    std::string vis = useCelsius
        ? ofToString(weather.visKm, 0) + " km"
        : ofToString(weather.visKm * 0.621371f, 0) + " mi";
    std::string rain = useCelsius
        ? ofToString(weather.precipMm, 1) + " mm"
        : ofToString(weather.precipMm / 25.4f, 2) + " in";

    float tx = 400, ty = 205, dx = 155, dy = 90;
    drawDetailTile("Humidity", ofToString(weather.humidity) + "%", tx, ty);
    drawDetailTile("Wind", wind, tx + dx, ty);
    drawDetailTile("Pressure", ofToString(weather.pressureMb, 0) + " mb", tx + dx * 2, ty);
    drawDetailTile("UV index", ofToString(weather.uv, 0), tx, ty + dy + 10);
    drawDetailTile("Visibility", vis, tx + dx, ty + dy + 10);
    drawDetailTile("Precipitation", rain, tx + dx * 2, ty + dy + 10);
}

void ofApp::drawDetailTile(const std::string & label, const std::string & value, float x, float y) {
    ofSetColor(255, 35);
    ofDrawRectRounded(x, y, 146, 80, 10);
    ofSetColor(255, 190);
    fontSmall.drawString(label, x + 14, y + 26);
    ofSetColor(255);
    fontSmall.drawString(value, x + 14, y + 58);
}

void ofApp::drawForecast() {
    float y = 420;
    float cardH = 230, gap = 14;

    // Day cards on the left
    for (size_t i = 0; i < weather.days.size() && i < 3; i++) {
        const DayForecast & d = weather.days[i];
        float x = 40 + i * (118 + gap);
        float w = 118;

        ofSetColor(0, 0, 0, 55);
        ofDrawRectRounded(x, y, w, cardH, 14);

        ofSetColor(255);
        drawCenteredText(fontBold, i == 0 ? "Today" : dayName(d.date), x + w / 2, y + 30);
        drawIcon(d.iconUrl, x + w / 2 - 32, y + 40, 64);
        ofSetColor(255);
        drawCenteredText(fontMedium, temp(d.maxC, d.maxF), x + w / 2, y + 128);
        ofSetColor(255, 170);
        drawCenteredText(fontMedium, temp(d.minC, d.minF), x + w / 2, y + 152);
        ofSetColor(150, 210, 255);
        drawCenteredText(fontSmall, "Rain " + ofToString(d.chanceOfRain) + "%", x + w / 2, y + 185);
        ofSetColor(255, 190);
        // Condition text is long, so only show the first word(s) that fit
        std::string cond = d.conditionText;
        while (cond.size() > 3 && fontSmall.stringWidth(cond) > w - 10) cond.pop_back();
        drawCenteredText(fontSmall, cond, x + w / 2, y + 208);
    }

    // Hourly graph for today on the right
    drawHourlyGraph(40 + 3 * (118 + 14) + 6, y, 840 - (3 * (118 + 14) + 6), cardH);
}

void ofApp::drawHourlyGraph(float x, float y, float w, float h) {
    ofSetColor(0, 0, 0, 55);
    ofDrawRectRounded(x, y, w, h, 14);

    ofSetColor(255);
    fontBold.drawString("Today by hour", x + 18, y + 30);

    if (weather.days.empty() || weather.days[0].hours.size() < 2) {
        ofSetColor(255, 170);
        fontSmall.drawString("Hourly data not available", x + 18, y + 60);
        return;
    }

    const auto & hours = weather.days[0].hours;
    float left = x + 44, right = x + w - 24, top = y + 56, bottom = y + h - 40;

    // Find the range (in the chosen unit) so the line fills the plot area
    float lo = 1e9, hi = -1e9;
    for (const auto & hp : hours) {
        float t = useCelsius ? hp.tempC : hp.tempF;
        lo = std::min(lo, t);
        hi = std::max(hi, t);
    }
    if (hi - lo < 1.f) { hi += 1; lo -= 1; }

    // Horizontal guide lines + y labels
    for (int g = 0; g <= 2; g++) {
        float val = ofMap(g, 0, 2, lo, hi);
        float gy = ofMap(val, lo, hi, bottom, top);
        ofSetColor(255, 40);
        ofDrawLine(left, gy, right, gy);
        ofSetColor(255, 180);
        fontSmall.drawString(ofToString(val, 0), x + 12, gy + 4);
    }

    // The line itself
    ofPolyline line;
    for (size_t i = 0; i < hours.size(); i++) {
        float t = useCelsius ? hours[i].tempC : hours[i].tempF;
        float px = ofMap(i, 0, hours.size() - 1, left, right);
        float py = ofMap(t, lo, hi, bottom, top);
        line.addVertex(px, py);
    }
    ofSetColor(255);
    ofSetLineWidth(3);
    line.getSmoothed(2).draw();
    ofSetLineWidth(1);

    // X labels every 6 hours
    for (size_t i = 0; i < hours.size(); i += 6) {
        float px = ofMap(i, 0, hours.size() - 1, left, right);
        ofSetColor(255, 180);
        fontSmall.drawString(ofToString((int)i, 2, '0') + ":00", px - 18, y + h - 14);
    }

    // Marker for the current hour
    int nowHour = 0;
    if (weather.localTime.size() >= 13) nowHour = ofToInt(weather.localTime.substr(11, 2));
    if (nowHour >= 0 && nowHour < (int)hours.size()) {
        float t = useCelsius ? hours[nowHour].tempC : hours[nowHour].tempF;
        float px = ofMap(nowHour, 0, hours.size() - 1, left, right);
        float py = ofMap(t, lo, hi, bottom, top);
        ofSetColor(255, 200, 60);
        ofDrawCircle(px, py, 6);
    }
}
