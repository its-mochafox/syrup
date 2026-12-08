#pragma once

#include <vector>

namespace syrup
{

/** A wavetable: a stack of single-cycle frames of Wavetable::frameSize samples,
    each frame band-limited to at most frameSize/2 harmonics.

    Mip-mapped band-limiting (Serum style): prepareMipmaps() builds extra levels
    where level L keeps only the lowest (frameSize/2 >> L) harmonics of every
    frame. The oscillator picks the highest level whose harmonic ceiling still
    stays below Nyquist for the current playback frequency, which removes
    aliasing when playing notes far above the table's nominal pitch.
*/
class Wavetable
{
public:
    static constexpr int frameSize = 2048;
    static constexpr int maxFrames = 256;
    static constexpr int maxMipLevels = 9; // level 8 keeps 4 harmonics

    Wavetable() = default;
    explicit Wavetable (std::vector<std::vector<float>> framesIn);

    bool isValid() const noexcept { return !frames_.empty(); }
    int getNumFrames() const noexcept { return static_cast<int> (frames_.size()); }
    int getNumMipLevels() const noexcept { return mipLevels_; }

    /** Replaces the frame content (level 0) and invalidates any mipmaps. */
    void setFrames (std::vector<std::vector<float>> framesIn);

    /** Builds all mip levels from the current frames. Call once after loading. */
    void prepareMipmaps (int levels = maxMipLevels);

    /** Single-frame read with linear interpolation. position is in [0, 1). */
    float getFrameSample (int frameIndex, float position, int mipLevel = 0) const;

    /** Reads the table at tablePosition (frame morph, [0,1) wraps) and phase
        (playhead within the frame, [0,1)). mipLevel selects the band-limit level.
    */
    float getMorphedSample (float tablePosition, float phase, int mipLevel = 0) const;

    /** Returns the best mip level for playing at frequency without aliasing:
        the smallest level whose harmonic ceiling is still below Nyquist.
    */
    static int mipLevelForFrequency (float frequencyHz, float sampleRateHz);

    const std::vector<std::vector<float>>& getFrames() const noexcept { return frames_; }

private:
    float getMipSample (int frameIndex, float position, int mipLevel) const;

    std::vector<std::vector<float>> frames_;
    std::vector<float> mipData_; // levels 1..n-1, level-major, frame-major
    int mipLevels_ = 1;
};

} // namespace syrup