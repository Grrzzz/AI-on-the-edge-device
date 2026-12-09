#ifndef CLASSFLOWCNNGENERAL_H
#define CLASSFLOWCNNGENERAL_H

#include <cstdint>

#include "ClassFlowDefineTypes.h"
#include "ClassLogImage.h"
#include "CTfLiteClass.h"
#include "ClassLogImage.h"
#include "cfgDataStruct.h"


class ClassFlowCNNGeneral : public ClassLogImage
{
  protected:
    const CfgData::SectionDigit *sectionDigitPtr = nullptr;
    const CfgData::SectionAnalog *sectionAnalogPtr = nullptr;

    std::string cnnName;
    CNNType cnnType;

    CTfLiteClass *tflite = nullptr;
    std::string cnnModelFile;
    int modelWidth;
    int modelHeight;
    int modelChannel;
    float cnnGoodThreshold;

    bool saveAllFiles;

    bool roiCacheEnabled = false;
    float roiCacheThreshold = 0.1f;
    int roiCacheMaxAge = 10;
    int roiCacheMinConfidence = 80;
    int64_t roiAvgRunUs = 0;   // Measured duration of one real network run of a ROI (moving average) [us], 0: not measured yet
    int64_t roiAllocUs = 0;    // Measured duration of allocating the tensors (moving average) [us]

    // ROI cache helpers (static and pure, so they can be unit tested)
    static bool fingerprintFromPixels(const uint8_t *data, int w, int h, int ch, float *out);
    static bool fingerprintMatches(const float *a, const float *b, float threshold);

    bool computeFingerprint(const CImage &img, float *out) const;
    bool roiCacheHit(RoiData &roi, const float *fingerprint, bool alignOk) const;

    int evalAnalogNumber(int _value, int _resultPreviousNumber) const;
    int evalDigitNumber(int _value, int _valuePreviousNumber, int _resultPreviousNumber, bool _isPreviousAnalog = false,
                        int _analogDigitSyncValue = 92) const;
    int evalAnalogToDigitTransition(int _value, int _valuePreviousNumber, int _resultPreviousNumber, int _analogDigitSyncValue) const;

    bool resolveNetworkParameter();
    bool doExtractRoi(const std::string time);
    bool doInvokeCnn(const std::string time);

  public:
    ClassFlowCNNGeneral(std::string _cnnName, CNNType _cnnType = CNNTYPE_AUTODETECT);
    virtual ~ClassFlowCNNGeneral();

    bool loadParameter();
    bool doFlow(std::string time);
    void doPostProcessEventHandling();

    std::string getReadout(SequenceData *sequence, int _valuePreviousNumber = -1, int _resultPreviousNumber = -1) const;

    void drawROI(CImage &image);

    CNNType getCNNType() const { return cnnType; };
    bool cnnTypeAllowExtendedResolution() const;

    std::string name() { return "ClassFlowCNNGeneral - " + cnnName; };
};

#endif // CLASSFLOWCNNGENERAL_H
