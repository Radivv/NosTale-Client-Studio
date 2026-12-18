#pragma once
#include <string>

// Game function calls. Patterns and calling conventions from NosBoost-ControllerSupport (bazizyon, MIT),
// verified on client 0.9.3.3263 (every pattern matches exactly once). Call from the game thread only.
namespace GameApi
{
    bool PlayerPos(int& x, int& y);                       // from game memory; false = none
    bool TargetNearestMonster(int maxDistance = 30);       // selects the nearest monster
    bool TalkNearestNpc(int maxDistance = 30);             // talks to the nearest NPC (the game walks there itself)
    bool WalkTo(int x, int y);                             // walks to tile x,y
    bool Stop();                                           // stops the current action
    bool CameraRotate(float delta);                        // horizontal rotation
    bool CameraTilt(float delta);                          // camera angle
    bool CameraZoom(float delta);                          // zoom
    bool CameraSetZoomLimit(float maxValue);               // zoom out further than the game allows
    bool CameraValue(const std::string& key, float& out);  // cam_zoom, cam_zoom_min, cam_zoom_max, cam_yaw
    std::string Status();                                  // what was found (for the log)
}
