#pragma once
#include "folio_audio.h"
#include "sound.h"

namespace banana::folio {
// Private preset. Its id cannot collide with a TF2 file of the same name.
struct Coffee {
	static constexpr const char* id="preset/Retro-Game-Corps.mp3";
	static constexpr const char* flag="/folio-coffee.txt";
	enum Phase { Idle, Intro, Found, Error } phase=Idle;
	bool available=false;
	double started=0,duration=6000,finished=-1;
	bool video=false;
	static constexpr double leadMs=300;
	static bool unlocked(const std::string& dir) {
		if (dir.empty()) return false;
		std::string file=dir+flag;
		int fd=open(file.c_str(),O_RDONLY|O_NOFOLLOW|O_NONBLOCK|O_CLOEXEC);
		if (fd<0) return false;
		struct stat st{};
		char buf[4];
		bool ok=!fstat(fd,&st) && S_ISREG(st.st_mode) && st.st_size==4 &&
			read(fd,buf,4)==4 && !memcmp(buf,"RGC\n",4);
		close(fd);
		return ok;
	}
	void probe() {
		struct stat st{};
		available=!lstat((presetRoot()+"/"+(id+7)).c_str(),&st) && S_ISREG(st.st_mode) && st.st_size>0;
	}
	void begin(double now,MediaOutput* out,size_t frames=0) {
		auto intro=Mp3::openSong(id);
		if (!intro) { phase=Error; return; }
		video=false;
		if (frames) if (auto synced=Mp3::openIntro()) {
			intro=synced;
			video=true;
			intro->lead=Mp3::leadFrames;
		}
		finished=-1;
		started=now;
		phase=Intro;
		intro->menuPreview=true;
		intro->excerptFrames=video?long(frames)*1600:6*48000;
		duration=intro->excerptFrames/48.+(video?leadMs:0);
		if (out) out->stream(intro);
	}
	void finish(const std::string& dir,MediaOutput* out) {
		if (phase!=Intro) return;
		if (out) out->background(dir);
		phase=unlocked(dir) || (!dir.empty() && replaceFile(dir+flag,"RGC\n")) ? Found : Error;
	}
	void cancel(const std::string& dir,MediaOutput* out) {
		if (phase==Intro && out) out->background(dir);
		phase=Idle;
	}
};
}
