#include "TextBox.h"

void TextBox::setup(const ofRectangle & b, const std::string & ph, ofTrueTypeFont * f) {
    bounds = b;
    placeholder = ph;
    font = f;
}

void TextBox::draw() const {
    // Box
    ofFill();
    ofSetColor(255, 255, 255, focused ? 255 : 210);
    ofDrawRectRounded(bounds, 10);
    ofNoFill();
    ofSetColor(focused ? ofColor(60, 120, 220) : ofColor(200));
    ofSetLineWidth(2);
    ofDrawRectRounded(bounds, 10);
    ofFill();

    float textX = bounds.x + 14;
    float baseline = bounds.y + bounds.height / 2 + 6;

    if (text.empty()) {
        ofSetColor(150);
        font->drawString(placeholder, textX, baseline);
    } else {
        ofSetColor(30);
        font->drawString(text, textX, baseline);
    }

    // Blinking cursor (visible for half of every second)
    if (focused && (ofGetElapsedTimeMillis() / 500) % 2 == 0) {
        float cursorX = textX + font->stringWidth(text.substr(0, cursor));
        ofSetColor(30);
        ofSetLineWidth(2);
        ofDrawLine(cursorX, bounds.y + 10, cursorX, bounds.y + bounds.height - 10);
    }
    ofSetLineWidth(1);
}

bool TextBox::keyPressed(int key) {
    if (!focused) return false;

    if (key == OF_KEY_BACKSPACE) {
        if (cursor > 0) {
            text.erase(cursor - 1, 1);
            cursor--;
        }
        return true;
    }
    if (key == OF_KEY_DEL) {
        if (cursor < (int)text.size()) text.erase(cursor, 1);
        return true;
    }
    if (key == OF_KEY_LEFT) {
        if (cursor > 0) cursor--;
        return true;
    }
    if (key == OF_KEY_RIGHT) {
        if (cursor < (int)text.size()) cursor++;
        return true;
    }
    // Printable ASCII only (keeps the byte-based cursor logic simple)
    if (key >= 32 && key < 127 && text.size() < maxLength) {
        text.insert(cursor, 1, (char)key);
        cursor++;
        return true;
    }
    return false;
}

void TextBox::mousePressed(int x, int y) {
    focused = bounds.inside(x, y);
}
