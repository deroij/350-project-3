#pragma once

#include <unordered_map>

#include "MathUtil.h"
#include "Entity.h"

namespace ECSEngine {

// Loops objects not connected to the camera back to the other side of the screen
class ScrollingComponent {
public:
    float scrollSpeed;
    float height;
};

}  // namespace ECSEngine
