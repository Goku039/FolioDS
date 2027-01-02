#pragma once
#include "../rnds/RndsUI.h"
#include "../third_party/stb_image.h"
#include <fstream>
#include <algorithm>

namespace banana::folio {
// Frames are independent. Seek by elapsed time instead of queuing late frames.
// Only the current texture survives the draw. Never unpack a whole movie on TF1.
struct IntroClip {
	std::ifstream input;
	std::vector<std::pair<long,unsigned>> index;
	rnds::TexPtr texture;
	int last=-1;
	void clear() {
		input.close(); input.clear(); index.clear(); texture.reset(); last=-1;
	}
	unsigned word() {
		unsigned char b[4]={};
		input.read((char*)b,4);
		return b[0]|unsigned(b[1])<<8|unsigned(b[2])<<16|unsigned(b[3])<<24;
	}
	bool open(const std::string& path) {
		clear();
		input.open(path,std::ios::binary|std::ios::ate);
		auto bytes=input.tellg();
		if (bytes<12 || bytes>25*1024*1024) return false;
		input.seekg(0);
		if (word()!=0x34434752) return false;
		unsigned count=word();
		if (!count || count>290) return false;
		long offset=8;
		for (unsigned i=0;i<count;i++) {
			auto size=word();
			offset+=4;
			if (!input || size==0 || size>700000 || offset+long(size)>bytes) return false;
			index.emplace_back(offset,size);
			offset+=size;
			input.seekg(offset);
		}
		return offset==bytes;
	}
	bool draw(rnds::Backend& be,float scale,double ms) {
		if (index.empty()) return false;
		int frame=std::min(int(ms*30/1000),int(index.size())-1);
		if (frame!=last) {
			auto entry=index[frame];
			std::vector<uint8_t> buf(entry.second);
			input.seekg(entry.first);
			input.read((char*)buf.data(),buf.size());
			rnds::Bitmap img;
			int channels=0;
			if (!input || !stbi_info_from_memory(buf.data(),int(buf.size()),&img.w,&img.h,&channels)
					|| img.w!=640 || (img.h!=360 && img.h!=420)) { clear(); return false; }
			auto* pixels=stbi_load_from_memory(buf.data(),int(buf.size()),&img.w,&img.h,&channels,4);
			if (!pixels) { clear(); return false; }
			img.px.assign(pixels,pixels+img.w*img.h*4);
			stbi_image_free(pixels);
			// Extra rows on crossing frames carry the word to the physical
			// bottom. Only the upper border needs blending into the white field.
			int depth=4+4*std::clamp(std::min(frame-272,294-frame),0,6);
			for (int y=0;y<depth;++y) {
				float t=float(y)/(depth-1);
				int weight=int(255*t*t*(3-2*t)+.5f);
				auto row=&img.px[y*img.w*4];
				for (int x=0;x<img.w;++x,row+=4)
					for (int c=0;c<3;++c)
						row[c]=255-((255-row[c])*weight+127)/255;
			}
			texture=be.upload(img,true);
			last=frame;
		}
		if (!texture) return false;
		be.fill(0,0,640*scale,480*scale,rnds::Color(1,1,1));
		be.draw(texture,0,60*scale,640*scale,texture->h*scale,rnds::Color(1,1,1));
		return true;
	}
};
}
