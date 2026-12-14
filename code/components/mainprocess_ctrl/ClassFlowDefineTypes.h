#ifndef CLASSFLOWDEFINETYPES_H
#define CLASSFLOWDEFINETYPES_H

#include <vector>

#include "cfgDataStruct.h"
#include "CImage.h"
#include "CImageJpg.h"
#include "ValueGuard.h"


enum CNNType {
    CNNTYPE_NONE,
    CNNTYPE_AUTODETECT,
    CNNTYPE_ANALOG_CONT,
    CNNTYPE_ANALOG_CLASS100,
    CNNTYPE_DIGIT_CLASS11,
    CNNTYPE_DIGIT_DOUBLE_HYBRID10,
    CNNTYPE_DIGIT_CLASS100
};


struct FlowImageData {
    CImage *imgProcess = nullptr;
    CImageJpg *imgVisu = nullptr;
    CImageJpg *imgRaw = nullptr; // Raw camera image of the actual cycle (for the WebUI)
};


struct AlignmentMarker {
    CImage *markerImage = nullptr;
    std::string markerImageFilename;
    std::string errorMsg = "";
    int alignmentAlgo = ALIGNALGO_ROTATE_AND_ALIGN_SAD_1CH;
    int targetX = 0;
    int targetY = 0;
    int width = 0;
    int height = 0;
    int foundX = 0;
    int foundY = 0;
    int searchX = 0;
    int searchY = 0;
};


struct RoiData { // ROI
    const struct RoiElement *param = nullptr;
    CImage *imageRoi = nullptr;
    CImage *imageRoiResized = nullptr;
    bool isRejected = false;       // Only used for dig-cont models
    int confidencePct = -1;        // Confidence of the result in percent (0-100), -1: model gives none
    int CNNResult = -10;           // Normalized to 0-99 (exception for class11: 0-10: 0-9+NaN), default: negative number equal to "-1.0"
    std::string sCNNResult = "-1"; // Result clamped and converted to string for visualization purpose

    // ROI cache (RAM only): result of the last real network run and the fingerprint of its input
    float cacheFingerprint[64] = {};
    bool cacheValid = false;    // a real run is stored
    int cacheAge = 0;           // cycles since that real run
    bool cached = false;        // this cycle's result came from the cache
    int cacheResult = -10;
    std::string cacheSResult;
    int cacheConfidence = -1;
};


struct SequenceData {
    int sequenceId;           // Sequence ID
    std::string sequenceName; // Sequence name

    std::vector<RoiData *> digitRoi;  // Digit ROIs
    std::vector<RoiData *> analogRoi; // Analog ROIs

    bool isFallbackValueValid = false;   // Fallback value is valid in terms of not being outdated
    bool isActualValueANumber = false;   // Actual value is valid number (further processing possible)
    bool isActualValueConfirmed = false; // Actual value is without any deviation (fully processed by post-processing without deviation)
    int correctedDecimalShift = 0;       // Decimal shift parameter adapted by actual configuration
    int decimalPlaceCount = 0;           // No of decimal places

    time_t timeProcessed;         // Time of actual source image was taken (== actual result time)
    time_t timeFallbackValue;     // Time of FallbackValue in seconds
    double ratePerMin = 0.0;      // Rate per minute (e.g. m3/min)
    double ratePerInterval = 0.0; // Rate per interval, value delta between actual and fallback value, e.g. dV/dT (actual value -
                                  // fallbackvalue) / (actual processing timestamp - fallbackvalue processing timestamp)
    double actualValue = 0.0;     // Actual result value
    double fallbackValue = 0.0;   // Fallback value, equal the last successful processed value (legacy name: prevalue)

    std::string sTimeProcessed;           // Processed timestamp -> Time of last processing
    std::string sTimeFallbackValue;       // FallbackValue timestamp -> Time of last valid value
    std::string sRatePerMin = "0.0";      // Rate per minute, based on time between last valid and actual reading
    std::string sRatePerInterval = "0.0"; // Rate per interval, value delta between actual value and last valid value (fallback value)
    std::string sRawValue = "";           // Raw value (possibly incl. N & leading 0)
    std::string sActualValue = "";        // Value of actual valid reading, incl. post-processing corrections
    std::string sFallbackValue = "";      // Fallback value, equal to last valid reading (legacy name: prevalue)
    std::string sValueStatus = "";        // Value status

    const struct PostProcessingPerSequence *paramPostProc = nullptr;
    ValueGuard valueGuard; // Self-healing plausibility guard (hold large steps, roll back outliers)
};

#endif // CLASSFLOWDEFINETYPES_H
