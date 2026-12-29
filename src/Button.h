#pragma once
#include "ofMain.h"

// A simple clickable rounded button with hover feedback.
class Button {
public:
    void setup(const ofRectangle & bounds, const std::string & label, ofTrueTypeFont * font);
    void draw() const;

    void setLabel(const std::string & newLabel) { label = newLabel; }
    void setEnabled(bool value) { enabled = value; }
    void setColor(const ofColor & c) { baseColor = c; }

    void mouseMoved(int x, int y) { hovered = bounds.inside(x, y); }
    // True if this click landed on an enabled button.
    bool wasClicked(int x, int y) const { return enabled && bounds.inside(x, y); }

private:
    ofRectangle bounds;
    std::string label;
    ofTrueTypeFont * font = nullptr;
    bool hovered = false;
    bool enabled = true;
    ofColor baseColor = ofColor(60, 120, 220);
};
