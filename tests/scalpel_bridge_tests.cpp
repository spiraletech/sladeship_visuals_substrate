#include "dsp/PrismDsp.h"
#include <algorithm>
#include <cmath>
#include <iostream>
#include <limits>
#include <vector>
using namespace sladeship::prism;
int main() {
    constexpr double pi=3.14159265358979323846;
    for (unsigned rate : {8000u,44100u,48000u,96000u,192000u}) {
        PrismDsp dsp(rate);
        const auto fail=[&](const char* s){std::cerr<<rate<<": "<<s<<"\n";return 1;};
        if(dsp.analyze().valid) return fail("unprimed");
        for(float v:dsp.frame().calibratedSpectrumDb) if(v!=-144.f) return fail("initial floor");
        std::vector<float> samples(kFftSize*2);
        const unsigned bin=85;
        for(std::size_t i=0;i<kFftSize;++i) samples[i*2]=samples[i*2+1]=float(.5*std::sin(2*pi*bin*i/kFftSize));
        const auto original=samples;
        dsp.pushInterleaved(samples.data(),kFftSize,2);
        const auto& f=dsp.analyze();
        const auto idx=::prism::analysis::LabBands::indexForFrequency(float(bin)*rate/kFftSize);
        if(!f.valid || std::abs(f.calibratedSpectrumDb[idx]+6.0206f)>.15f) return fail("PCM Hann calibration");
        if(samples!=original || std::abs(f.rms-.353553f)>.001f) return fail("read-only / legacy RMS");
        for(std::size_t i=0;i<kSpectrumBands;++i) {
            const auto db=f.calibratedSpectrumDb[i];
            if(!std::isfinite(db) || db < -144.001f || db > 12.001f) return fail("bounds");
            if(::prism::analysis::LabBands::centreFrequency(int(i))>rate*.5f && db!=-144.f) return fail("Nyquist mask");
        }
        dsp.reset();
        std::fill(samples.begin(),samples.end(),0.f);
        samples[0]=std::numeric_limits<float>::quiet_NaN();
        dsp.pushInterleaved(samples.data(),kFftSize,2);
        for(float db:dsp.analyze().calibratedSpectrumDb) if(db!=-144.f) return fail("reset / sanitized silence");
    }
    std::cout<<"PASS: Scalpel calibrated telemetry bridge, read-only PCM, rate bounds, reset and silence\n";
}
