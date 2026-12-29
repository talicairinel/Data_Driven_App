#include "IconCache.h"

void IconCache::setup() {
    ofAddListener(ofURLResponseEvent(), this, &IconCache::urlResponse);
}

// The API returns protocol-relative paths such as
// "//cdn.weatherapi.com/weather/64x64/day/116.png".
std::string IconCache::fullUrl(const std::string & iconPath) {
    if (iconPath.rfind("//", 0) == 0) return "https:" + iconPath;
    return iconPath;
}

ofImage * IconCache::get(const std::string & iconPath) {
    if (iconPath.empty()) return nullptr;
    std::string url = fullUrl(iconPath);

    auto found = images.find(url);
    if (found != images.end()) return &found->second;

    if (pending.count(url) == 0) {
        pending.insert(url);
        ofLoadURLAsync(url, prefix + url);
    }
    return nullptr;
}

void IconCache::urlResponse(ofHttpResponse & response) {
    const std::string & name = response.request.name;
    if (name.rfind(prefix, 0) != 0) return;                 // not an icon request

    std::string url = name.substr(prefix.size());
    pending.erase(url);

    if (response.status != 200) return;                     // icon is optional: just skip

    ofImage img;
    if (img.load(response.data)) {
        images[url] = img;
    }
}
