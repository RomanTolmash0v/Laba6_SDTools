#pragma once


#include "ImageBMP.h"

enum class WatermarkPosition {
    TopLeft,
    TopRight,
    BottomLeft,
    BottomRight,
    Center
};

enum class OversizePolicy {
    Error,
    Crop
};

enum class WatermarkStatus {
    Ok,
    EmptyImage,
    UnsupportedFormat,
    MarkTooLarge 
};

struct WatermarkOptions {
    WatermarkPosition position = WatermarkPosition::BottomRight;
    OversizePolicy oversize = OversizePolicy::Crop;
    double opacity = 1.0;
};

class WatermarkProcessor {
public:
    static WatermarkStatus applyWatermark(ImageBMP& base,
                                          const ImageBMP& mark,
                                          const WatermarkOptions& options = WatermarkOptions());

    static const char* statusMessage(WatermarkStatus status);
};

inline WatermarkStatus applyWatermark(ImageBMP& base,
                                      const ImageBMP& mark,
                                      const WatermarkOptions& options = WatermarkOptions()) {
    return WatermarkProcessor::applyWatermark(base, mark, options);
}
