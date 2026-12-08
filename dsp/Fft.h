#pragma once

#include <cstddef>
#include <vector>

namespace syrup
{

/** In-place iterative radix-2 FFT. The size must be a power of two. */
class Fft
{
public:
    explicit Fft (std::size_t sizeIn);

    /** Transforms re/im in place. When inverse is true the inverse transform is
        performed, scaled by 1/n, so that transform(inverse) after transform
        restores the original values.
    */
    void transform (std::vector<float>& re, std::vector<float>& im, bool inverse) const;

    std::size_t size() const noexcept { return n_; }

private:
    std::size_t n_;
    std::vector<std::size_t> reversal_;
};

} // namespace syrup