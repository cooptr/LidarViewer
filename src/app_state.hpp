#pragma once
#include <string>
struct AppState {
    double x = 0.0;
    double y = 0.0;
    float yaw = 0.0f;
    float pitch = 0.0f;
    float distance = 3.0f;
    bool dragging = false;
    float pointSize = 3.0f;
    int colorMode = 0;
    bool loadRequested = false;
    std::string pendingPath;
    std::string statusMessage;   // shown in the Controls panel
    bool statusIsError = false;
};
