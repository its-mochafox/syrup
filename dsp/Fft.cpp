#include "Fft.h"

#include <cmath>
#include <numbers>
#include <stdexcept>

namespace syrup
{

Fft::Fft (std::size_t sizeIn)
    : n_ (sizeIn)
{
    if (n_ == 0 || (n_ & (n_ - 1)) != 0)
        throw std::invalid_argument ("Fft size must be a power of two");

    reversal_.resize (n_);
    std::size_t bits = 0;
    for (std::size_t t = 1; t < n_; t <<= 1)
        ++bits;

    for (std::size_t i = 0; i < n_; ++i)
    {
        std::size_t r = 0;
        for (std::size_t b = 0; b < bits; ++b)
            if ((i >> b) & 1)
                r |= std::size_t (1) << (bits - 1 - b);
        reversal_[i] = r;
    }
}

void Fft::transform (std::vector<float>& re, std::vector<float>& im, bool inverse) const
{
    if (re.size() != n_ || im.size() != n_)
        throw std::invalid_argument ("Fft::transform: buffer size mismatch");

    // Stage twiddles are e^(∓2πi·j/len); the per-stage angle scale is therefore
    // ∓2π and gets divided by the stage length below (NOT by n_).
    const double angleScale = (inverse ? 2.0 : -2.0) * std::numbers::pi_v<double>;

    // Bit-reorder into place.
    for (std::size_t i = 0; i < n_; ++i)
    {
        const std::size_t r = reversal_[i];
        if (r > i)
        {
            std::swap (re[i], re[r]);
            std::swap (im[i], im[r]);
        }
    }

    for (std::size_t len = 2; len <= n_; len <<= 1)
    {
        const double step = angleScale / static_cast<double> (len);

        for (std::size_t i = 0; i < n_; i += len)
        {
            for (std::size_t j = 0; j < len / 2; ++j)
            {
                const double ang = step * static_cast<double> (j);
                const float wr = static_cast<float> (std::cos (ang));
                const float wi = static_cast<float> (std::sin (ang));

                const std::size_t even = i + j;
                const std::size_t odd = even + len / 2;

                const float tr = wr * re[odd] - wi * im[odd];
                const float ti = wr * im[odd] + wi * re[odd];

                re[odd] = re[even] - tr;
                im[odd] = im[even] - ti;
                re[even] += tr;
                im[even] += ti;
            }
        }
    }

    if (inverse)
    {
        const float scale = 1.0f / static_cast<float> (n_);
        for (std::size_t i = 0; i < n_; ++i)
        {
            re[i] *= scale;
            im[i] *= scale;
        }
    }
}

} // namespace syrup