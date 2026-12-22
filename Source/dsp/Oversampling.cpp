#include "Oversampling.h"
#include "FirDesign.h"

namespace mateo::dsp
{
namespace
{
PolyComponent makeComponent (const std::vector<double>& h, int phase, double scale)
{
    std::vector<double> c;
    for (size_t i = (size_t) phase; i < h.size(); i += 2) c.push_back (h[i] * scale);
    int first = 0, last = (int) c.size() - 1;
    while (first < last && c[(size_t) first] == 0.0) ++first;
    while (last > first && c[(size_t) last] == 0.0) --last;
    PolyComponent pc;
    pc.offset = first;
    pc.c.assign (c.begin() + first, c.begin() + last + 1);
    return pc;
}

HalfbandStageDesign makeStage (std::vector<double> h)
{
    HalfbandStageDesign d;
    d.h = std::move (h);
    d.up[0]   = makeComponent (d.h, 0, 2.0);
    d.up[1]   = makeComponent (d.h, 1, 2.0);
    d.down[0] = makeComponent (d.h, 0, 1.0);
    d.down[1] = makeComponent (d.h, 1, 1.0);
    d.groupDelay = firdesign::dcGroupDelay (d.h);
    d.historyLength = 1;
    for (const auto* pc : { &d.up[0], &d.up[1], &d.down[0], &d.down[1] })
        d.historyLength = std::max (d.historyLength, pc->offset + pc->len());
    return d;
}
} // namespace

OversamplingDesigns::OversamplingDesigns()
{
    for (int k = 1; k <= kMaxOsStages; ++k)
    {
        // pasmo przepustowe do 0.4535·fs bazowej, zaporowe od (2^(k-1) - 0.4535)·fs bazowej
        const double pass = kPassbandEdge / (double) (1 << k);
        const double transition = 0.5 - 2.0 * pass;
        int m = firdesign::halfbandCentre (transition, kAttenuationDb);
        if (k == 1)
        {
            if ((m & 1) == 0) ++m; // nieparzysty środek -> skrajne współczynniki niezerowe
        }
        else
        {
            const int mult = 1 << (k - 1); // całkowite opóźnienie etapu w próbkach bazowych
            m = ((m + mult - 1) / mult) * mult;
        }
        auto lin = firdesign::halfband (m, kAttenuationDb);
        auto minPh = firdesign::minimumPhase (lin);
        designs[0][k - 1] = makeStage (lin);
        designs[1][k - 1] = makeStage (minPh);
    }
}

const OversamplingDesigns& OversamplingDesigns::instance()
{
    static const OversamplingDesigns d;
    return d;
}

double OversamplingDesigns::latency (int numStages, OsPhase p) const
{
    double l = 0.0;
    for (int k = 1; k <= numStages; ++k)
        l += 2.0 * stage (k, p).groupDelay / (double) (1 << k);
    return l;
}

int OversamplingDesigns::historyLength (int k) const
{
    return std::max (designs[0][k - 1].historyLength, designs[1][k - 1].historyLength);
}

void UpStage::process (const double* in, double* out, int n) noexcept
{
    const auto& p0 = design->up[0];
    const auto& p1 = design->up[1];
    for (int i = 0; i < n; ++i)
    {
        hist.push (in[i]);
        const double* h = hist.data();
        out[2 * i]     = dot (p0.c.data(), h + p0.offset, p0.len());
        out[2 * i + 1] = dot (p1.c.data(), h + p1.offset, p1.len());
    }
}

void DownStage::process (const double* in, double* out, int n) noexcept
{
    const auto& d0 = design->down[0];
    const auto& d1 = design->down[1];
    for (int m = 0; m < n; ++m)
    {
        he.push (in[2 * m]);
        ho.push (m == 0 ? lastOdd : in[2 * m - 1]);
        out[m] = dot (d0.c.data(), he.data() + d0.offset, d0.len())
               + dot (d1.c.data(), ho.data() + d1.offset, d1.len());
    }
    if (n > 0) lastOdd = in[2 * n - 1];
}

void UpChain::prepare (int maxChunk)
{
    const auto& ds = OversamplingDesigns::instance();
    for (int k = 0; k <= kMaxOsStages; ++k) buf[k].assign ((size_t) (maxChunk << k), 0.0);
    for (int k = 0; k < kMaxOsStages; ++k)
    {
        stages[k].prepare (ds.historyLength (k + 1));
        stages[k].setDesign (&ds.stage (k + 1, OsPhase::Linear));
    }
    numStages = 0;
}

void UpChain::configure (int n, OsPhase phase) noexcept
{
    const auto& ds = OversamplingDesigns::instance();
    numStages = clampv (n, 0, kMaxOsStages);
    for (int k = 0; k < kMaxOsStages; ++k) stages[k].setDesign (&ds.stage (k + 1, phase));
}

void UpChain::reset() noexcept
{
    for (auto& s : stages) s.reset();
}

double* UpChain::process (const double* in, int n) noexcept
{
    std::copy (in, in + n, buf[0].data());
    for (int k = 0; k < numStages; ++k)
        stages[k].process (buf[k].data(), buf[k + 1].data(), n << k);
    return buf[numStages].data();
}

void DownChain::prepare (int maxChunk)
{
    const auto& ds = OversamplingDesigns::instance();
    for (int k = 0; k < kMaxOsStages; ++k) buf[k].assign ((size_t) (maxChunk << k), 0.0);
    for (int k = 0; k < kMaxOsStages; ++k)
    {
        stages[k].prepare (ds.historyLength (k + 1));
        stages[k].setDesign (&ds.stage (k + 1, OsPhase::Linear));
    }
    numStages = 0;
}

void DownChain::configure (int n, OsPhase phase) noexcept
{
    const auto& ds = OversamplingDesigns::instance();
    numStages = clampv (n, 0, kMaxOsStages);
    for (int k = 0; k < kMaxOsStages; ++k) stages[k].setDesign (&ds.stage (k + 1, phase));
}

void DownChain::reset() noexcept
{
    for (auto& s : stages) s.reset();
}

void DownChain::process (const double* osIn, double* out, int n) noexcept
{
    if (numStages == 0)
    {
        std::copy (osIn, osIn + n, out);
        return;
    }
    const double* src = osIn;
    for (int k = numStages - 1; k >= 0; --k)
    {
        double* dst = (k == 0) ? out : buf[k].data();
        stages[k].process (src, dst, n << k);
        src = dst;
    }
}
} // namespace mateo::dsp
