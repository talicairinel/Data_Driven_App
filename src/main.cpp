#include "ofMain.h"
#include "ofApp.h"

//========================================================================
int main() {
    ofGLWindowSettings settings;
    settings.setSize(920, 680);
    settings.windowMode = OF_WINDOW;
    auto window = ofCreateWindow(settings);
    window->setWindowTitle("Weather Now - Data Driven App");
    ofRunApp(window, std::make_shared<ofApp>());
    ofRunMainLoop();
}
