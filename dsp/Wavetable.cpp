#include "Wavetable.h"
#include "Fft.h"

#include <algorithm>
#include <cmath>

namespace syrup
{

Wavetable::Wavetable (std::vector<std::vector<float>> framesIn)
{
    setFrames (std::move (framesIn));
}

void Wavetable::setFrames (std::vector<std::vector<float>> framesIn)
{
    frames_ = std::move (framesIn);
    mipData_.clear();
    mipLevels_ = 1;

    for (auto& frame : frames_)
    {
        if (static_cast<int> (frame.size()) > frameSize)
            frame.resize (static_cast<std::size_t> (frameSize));
        while (static_cast<int> (frame.size()) < frameSize)
            frame.push_back (0.0f);
    }

    if (static_cast<int> (frames_.size()) > maxFrames)
        frames_.resize (static_cast<std::size_t> (maxFrames));
}

void Wavetable::prepareMipmaps (int levels)
{
    levels = std::clamp (levels, 1, maxMipLevels);
    mipLevels_ = levels;
    mipData_.clear();

    if (levels <= 1 || frames_.empty())
        return;

    const std::size_t numFrames = frames_.size();
    mipData_.resize (static_cast<std::size_t> (levels - 1) * numFrames * static_cast<std::size_t> (frameSize));

    Fft fft (static_cast<std::size_t> (frameSize));
    std::vector<float> re (static_cast<std::size_t> (frameSize)), im (static_cast<std::size_t> (frameSize));

    for (int level = 1; level < levels; ++level)
    {
        // Harmonics kept at this level.
        const int harmonics = frameSize / 2 >> level;

        for (std::size_t f = 0; f < numFrames; ++f)
        {
            for (int i = 0; i < frameSize; ++i)
            {
                re[static_cast<std::size_t> (i)] = frames_[f][static_cast<std::size_t> (i)];
                im[static_cast<std::size_t> (i)] = 0.0f;
            }

            fft.transform (re, im, false);

            // Zero everything above the level's harmonic ceiling (keep DC too).
            for (int k = harmonics + 1; k < frameSize / 2; ++k)
            {
                re[static_cast<std::size_t> (k)] = 0.0f;
                im[static_cast<std::size_t> (k)] = 0.0f;
                re[static_cast<std::size_t> (frameSize - k)] = 0.0f;
                im[static_cast<std::size_t> (frameSize - k)] = 0.0f;
            }

            fft.transform (re, im, true);

            std::copy (re.begin(), re.end(),
                       mipData_.begin() + (static_cast<std::size_t> (level - 1) * numFrames + f)
                           * static_cast<std::size_t> (frameSize));
        }
    }
}

float Wavetable::getMipSample (int frameIndex, float position, int mipLevel) const
{
    if (frameIndex < 0 || frameIndex >= getNumFrames())
        return 0.0f;

    if (mipLevel <= 0)
    {
        const auto& frame = frames_[static_cast<std::size_t> (frameIndex)];
        const float idx = position * static_cast<float> (frameSize);
        const int i0 = static_cast<int> (idx);
        const float frac = idx - static_cast<float> (i0);
        const float a = frame[static_cast<std::size_t> (i0)];
        const float b = frame[static_cast<std::size_t> ((i0 + 1) % frameSize)];
        return a + (b - a) * frac;
    }

    if (mipLevel >= mipLevels_)
        mipLevel = mipLevels_ - 1;

    const std::size_t numFrames = static_cast<std::size_t> (frames_.size());
    const std::size_t base = (static_cast<std::size_t> (mipLevel - 1) * numFrames
                              + static_cast<std::size_t> (frameIndex))
        * static_cast<std::size_t> (frameSize);

    const float idx = position * static_cast<float> (frameSize);
    const int i0 = static_cast<int> (idx);
    const float frac = idx - static_cast<float> (i0);
    const float a = mipData_[base + static_cast<std::size_t> (i0)];
    const float b = mipData_[base + static_cast<std::size_t> ((i0 + 1) % frameSize)];
    return a + (b - a) * frac;
}

float Wavetable::getFrameSample (int frameIndex, float position, int mipLevel) const
{
    return getMipSample (frameIndex, position - std::floor (position), mipLevel);
}

float Wavetable::getMorphedSample (float tablePosition, float phase, int mipLevel) const
{
    const int numFrames = getNumFrames();
    if (numFrames == 0)
        return 0.0f;

    const float p = tablePosition - std::floor (tablePosition);
    const float ph = phase - std::floor (phase);

    if (numFrames == 1)
        return getMipSample (0, ph, mipLevel);

    const float fp = p * static_cast<float> (numFrames - 1);
    const int i0 = static_cast<int> (fp);
    const int i1 = std::min (i0 + 1, numFrames - 1);
    const float frac = fp - static_cast<float> (i0);

    const float a = getMipSample (i0, ph, mipLevel);
    const float b = getMipSample (i1, ph, mipLevel);
    return a + (b - a) * frac;
}

int Wavetable::mipLevelForFrequency (float frequencyHz, float sampleRateHz)
{
    // Level L keeps (frameSize/2 >> L) harmonics. We need the smallest level
    // whose ceiling harmonic stays below Nyquist:
    //   (frameSize/2 >> L) <= sampleRate / (2 * frequency)
    // which is equivalent to L >= log2(frameSize * frequency / sampleRate).
    if (frequencyHz <= 0.0f || sampleRateHz <= 0.0f)
        return 0;

    const double x = static_cast<double> (frameSize) * static_cast<double> (frequencyHz)
                     / static_cast<double> (sampleRateHz);

    int level = 0;
    if (x > 1.0)
        level = static_cast<int> (std::ceil (std::log2 (x)));

    return std::clamp (level, 0, maxMipLevels - 1);
}

} // namespace syrup