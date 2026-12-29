#pragma once
#include "ofMain.h"

// Downloads weather icons in the background and keeps them so each icon is
// only ever fetched once per run.
class IconCache {
public:
    void setup();

    // Returns the image if it has arrived, otherwise nullptr (and starts the
    // download the first time it is asked for).
    ofImage * get(const std::string & iconPath);

private:
    void urlResponse(ofHttpResponse & response);
    static std::string fullUrl(const std::string & iconPath);

    std::map<std::string, ofImage> images;      // url -> loaded image
    std::set<std::string> pending;              // urls currently downloading
    const std::string prefix = "icon:";
};
