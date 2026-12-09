#include <ClassFlowCNNGeneral.h>

#include <vector>

class UnderTestRoiCache : public ClassFlowCNNGeneral
{
  public:
    using ClassFlowCNNGeneral::ClassFlowCNNGeneral;
    using ClassFlowCNNGeneral::fingerprintFromPixels;
    using ClassFlowCNNGeneral::fingerprintMatches;
};


static std::vector<uint8_t> roiCacheTestImage(int w, int h)
{
    std::vector<uint8_t> img(w * h);
    for (int y = 0; y < h; y++) {
        for (int x = 0; x < w; x++) {
            img[y * w + x] = (uint8_t)((x * 3 + y * 2) % 256);
        }
    }
    return img;
}


/**
 * @brief The ROI cache fingerprint: input validation, robustness against brightness / contrast changes
 * and sensitivity against a local change that the mean deviation alone would not see.
 */
void test_RoiCacheFingerprint()
{
    const int w = 64;
    const int h = 64;
    float base[64], other[64];
    const std::vector<uint8_t> img = roiCacheTestImage(w, h);

    // Invalid input
    TEST_ASSERT_FALSE(UnderTestRoiCache::fingerprintFromPixels(nullptr, w, h, 1, base));
    TEST_ASSERT_FALSE(UnderTestRoiCache::fingerprintFromPixels(img.data(), 4, 4, 1, base));
    TEST_ASSERT_FALSE(UnderTestRoiCache::fingerprintFromPixels(img.data(), w, h, 0, base));
    TEST_ASSERT_FALSE(UnderTestRoiCache::fingerprintFromPixels(img.data(), w, h, 1, nullptr));

    TEST_ASSERT_TRUE(UnderTestRoiCache::fingerprintFromPixels(img.data(), w, h, 1, base));

    // Same image: match, also with a threshold of zero
    TEST_ASSERT_TRUE(UnderTestRoiCache::fingerprintFromPixels(img.data(), w, h, 1, other));
    TEST_ASSERT_TRUE(UnderTestRoiCache::fingerprintMatches(base, other, 0.0f));

    // Normalized: mean 0
    float mean = 0.0f;
    for (int i = 0; i < 64; i++) {
        mean += base[i];
    }
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 0.0f, mean / 64.0f);

    // Brightness and contrast change (v * 0.8 + 20): still a match
    std::vector<uint8_t> darker(img.size());
    for (size_t i = 0; i < img.size(); i++) {
        darker[i] = (uint8_t)(img[i] * 0.8f + 20.0f);
    }
    TEST_ASSERT_TRUE(UnderTestRoiCache::fingerprintFromPixels(darker.data(), w, h, 1, other));
    TEST_ASSERT_TRUE(UnderTestRoiCache::fingerprintMatches(base, other, 0.10f));

    // Local change in one cell (e.g. a digit stroke): the mean deviation stays below the threshold (about 0.05 of 0.10),
    // but the single cell deviates strongly -> no match
    std::vector<uint8_t> local = img;
    for (int y = 24; y < 32; y++) {
        for (int x = 24; x < 32; x++) {
            local[y * w + x] = (uint8_t)((img[y * w + x] + 128) % 256);
        }
    }
    TEST_ASSERT_TRUE(UnderTestRoiCache::fingerprintFromPixels(local.data(), w, h, 1, other));
    TEST_ASSERT_FALSE(UnderTestRoiCache::fingerprintMatches(base, other, 0.10f));

    // RGB input is converted to gray: all channels equal gives the same fingerprint as the gray image
    std::vector<uint8_t> rgb(img.size() * 3);
    for (size_t i = 0; i < img.size(); i++) {
        rgb[i * 3] = rgb[i * 3 + 1] = rgb[i * 3 + 2] = img[i];
    }
    TEST_ASSERT_TRUE(UnderTestRoiCache::fingerprintFromPixels(rgb.data(), w, h, 3, other));
    TEST_ASSERT_TRUE(UnderTestRoiCache::fingerprintMatches(base, other, 0.001f));
}
