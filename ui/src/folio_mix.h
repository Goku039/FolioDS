#pragma once
#include <algorithm>
#include <cstdint>
#include <cstddef>

namespace banana::folio {
// 48 kHz. Studio previews and looping menu tracks share the same levels.
// Leave the standalone music player at its original volume.
struct MenuMix {
	float level=1;
	void reset() { level=1; }
	void add(int16_t* dst,const int16_t* stereo,size_t frames,int channels,
	         bool menu,bool cue,float effects)
	{
		// Ramp down over 3 ms and back over 160 ms. The second hand
		// never triggers ducking, so the music doesn't swell every second.
		for (size_t i=0;i<frames;i++) {
			if (menu) level=cue ? std::max(0.333333f,level-2.f/(3*144))
			                    : std::min(1.f,level+2.f/(3*7680));
			const float scale=menu ? level*effects/16.f : 1.f;
			for (int ch=0;ch<channels;ch++) {
				int v=channels==1 ? (int(stereo[i*2])+stereo[i*2+1])/2 : stereo[i*2+(ch%2)];
				auto& sample=dst[i*channels+ch];
				sample=std::clamp(sample+int(v*scale),-32768,32767);
			}
		}
	}
};
}
