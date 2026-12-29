#pragma once
#include "ofMain.h"

// A single-line text input field with a blinking cursor and placeholder.
class TextBox {
public:
    void setup(const ofRectangle & bounds, const std::string & placeholder, ofTrueTypeFont * font);
    void draw() const;

    // Returns true if the key was consumed by the box.
    bool keyPressed(int key);
    void mousePressed(int x, int y);

    const std::string & getText() const { return text; }
    void setText(const std::string & newText) { text = newText; cursor = (int)text.size(); }
    void setFocused(bool value) { focused = value; }
    bool isFocused() const { return focused; }

private:
    ofRectangle bounds;
    std::string text;
    std::string placeholder;
    ofTrueTypeFont * font = nullptr;
    bool focused = true;
    int cursor = 0;                     // index into text
    const size_t maxLength = 60;
};
