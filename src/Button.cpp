#include "Button.h"

void Button::setup(const ofRectangle & b, const std::string & l, ofTrueTypeFont * f) {
    bounds = b;
    label = l;
    font = f;
}

void Button::draw() const {
    ofColor fill = baseColor;
    if (!enabled) fill = ofColor(140);
    else if (hovered) fill = baseColor + ofColor(25, 25, 25);

    ofFill();
    ofSetColor(fill);
    ofDrawRectRounded(bounds, 10);

    // Centre the label
    ofRectangle textBox = font->getStringBoundingBox(label, 0, 0);
    float x = bounds.x + (bounds.width - textBox.width) / 2 - textBox.x;
    float y = bounds.y + (bounds.height - textBox.height) / 2 - textBox.y;
    ofSetColor(255);
    font->drawString(label, x, y);
}
