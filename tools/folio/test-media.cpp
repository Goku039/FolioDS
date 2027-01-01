// Generated noise and a virtual ALSA sink. No hardware, game files or music required.
#include "folio_media.h"
#include "folio_mix.h"
#include <filesystem>
#include "../rnds/RndsUI.h"
#include <cassert>
#include <chrono>
#include <fstream>
#include <thread>

namespace rnds { ThemeFiles themeFiles; }

int main(int argc,char** argv) {
	using namespace banana::folio;
	assert(argc==2);
	std::string dir=argv[1];
	setenv("FOLIO_TF2",argv[1],1);
	auto names=songs();
	assert(names.size()==3 && names[1]=="B.MP3");
	assert(!Mp3::openSong("../A.mp3") && !Mp3::openSong(names[2]));
	for (int i=0;i<2;i++) {
		auto s=Mp3::openSong(names[i]);
		assert(s);
		int16_t buf[960];
		bool heard=false;
		while (s->pull(buf,480,false)) {
			assert(s->elapsed<60000);
			if (s->elapsed==480) for (auto sample:buf) heard|=sample!=0;
		}
		assert(s->length>45000 && s->length<51000);
		assert(heard && std::abs(s->elapsed-48000)<500);
		assert(s->pull(buf,480,true)>0);
	}
	// Presets and personal files with the same name stay independent.
	namespace fs=std::filesystem;
	auto presets=dir+"/presets";
	fs::create_directory(presets);
	setenv("FOLIO_PRESETS",presets.c_str(),1);
	fs::copy_file(audioRoot()+"/A.mp3",presets+"/A.mp3");
	fs::create_symlink(audioRoot()+"/A.mp3",presets+"/link.mp3");
	assert(!Mp3::openSong("preset/../A.mp3") && !Mp3::openSong("preset/link.mp3"));
	Media studio;
	studio.enterMusic(dir,true);
	assert(studio.count()==4);
	studio.tab(Media::Background);
	assert(studio.count()==5 && studio.rows[0].id.empty() && studio.rows[1].id=="preset/A.mp3");
	assert(studio.rows[2].id=="A.mp3");
	const char* previewCue=nullptr;
	studio.pos=1;
	studio.player("y",previewCue);
	assert(studio.track && studio.track->menuPreview && studio.assigned.empty());
	studio.player("open",previewCue);
	AudioChoice saved;
	assert(saved.load(dir,2) && saved.name=="preset/A.mp3" && studio.status()=="Saved");
	assert(!saved.choose(dir,0,saved.name));
	setenv("FOLIO_TF2","/dev/null",1);
	studio.enterMusic(dir,true);
	studio.tab(Media::Background);
	assert(studio.count()==2 && studio.status()=="Current    A" && Mp3::openSong(saved.name));
	fs::remove(presets+"/A.mp3");
	assert(!Mp3::openSong(saved.name));
	setenv("FOLIO_TF2",argv[1],1);
	assert(!Mp3::openSong(saved.name));
	studio.pos=0;
	studio.player("open",previewCue);
	assert(saved.load(dir,2) && saved.name.empty());

	// A menu cue keeps its own level while the bed ramps under it.
	MenuMix mix;
	int16_t input[960],out[960]{};
	std::fill_n(input,960,16000);
	mix.add(out,input,480,2,true,false,1.f);
	assert(out[0]==4000 && out[959]==4000);
	std::fill_n(out,960,5000);
	mix.add(out,input,480,2,true,true,1.f);
	assert(out[0]>8900 && out[0]<9000 && out[959]==6000);
	for (int i=0;i<17;i++) {
		std::fill_n(out,960,0);
		mix.add(out,input,480,2,true,false,1.f);
	}
	assert(out[959]==4000);
	std::fill_n(out,960,0);
	mix.add(out,input,480,2,true,false,.4f);
	assert(out[959]==1600);
	std::fill_n(out,960,0);
	mix.add(out,input,480,2,false,false,.4f);
	assert(out[959]==16000);
	input[0]=-16000;
	out[0]=42;
	mix.add(out,input,1,1,true,false,1.f);
	assert(out[0]==42);
	// New assignments survive a restart. Bad inputs cannot replace one.
	AudioChoice c,d;
	for (int i=0;i<3;i++) {
		assert(c.choose(dir,i,names[i%2]));
		assert(!c.choose(dir,i,names[2]));
		assert(d.load(dir,i) && d.name==names[i%2]);
		assert(d.clip.size()==(i==2?0:AudioChoice::frames*2));
	}
	std::ofstream(dir+"/alsa.conf")<<"pcm.!default { type null }\n";
	setenv("ALSA_CONFIG_PATH",(dir+"/alsa.conf").c_str(),1);
	rnds::themeFiles.folioDS=true;
	banana::Sound sound(dir);
	sound.powerSounds(dir);
	sound.play("boot");
	Media m;
	// No mixer for deterministic tests of key routing and playback order.
	m.enterMusic(dir);
	const char* cue=nullptr;
	m.player("transport",cue);
	assert(m.playing==0 && m.track && !m.track->paused);
	m.player("next",cue);
	assert(m.playing==1 && m.page==Media::Player);
	m.player("transport",cue);
	m.player("prev",cue);
	assert(m.playing==0 && m.track->paused);
	m.player("transport",cue);
	assert(!m.track->paused);
	m.player("y",cue);
	m.track->done=true;
	m.tick();
	assert(m.repeat && m.playing==0 && !m.track->done);
	m.player("y",cue);
	m.enterMusic(dir,true);
	assert(m.page==Media::Start && !m.track);
	m.player("prev",cue);
	assert(m.page==Media::Background);
	m.player("next",cue);
	assert(m.page==Media::Start);
	m.enterMusic(dir,false,false);
	m.player("next",cue);
	assert(m.page==Media::Start); // old combined theme
	m.sound=&sound;
	m.enterMusic(dir);
	m.player("open",cue);
	assert(m.track);
	auto track=m.track;
	for (int i=0;i<200 && !track->done;i++) std::this_thread::sleep_for(std::chrono::milliseconds(5));
	assert(track->done && track->elapsed>45000);
	m.tick();
	assert(m.playing==1);
	m.player("x",cue);
	assert(!m.track);
	track=Mp3::openSong(names[0]);
	track->paused=true;
	sound.stream(track);
	assert(!track->elapsed);
	track->paused=false;
	sound.stream(track,true);
	sound.play("select");
	sound.release();
	sound.background(dir);
	sound.play("shutdown",true);
	sound.release();
	for (int i=0;i<3;i++) {
		assert(d.choose(dir,i,""));
		assert(c.load(dir,i) && c.name.empty() && c.clip.empty());
	}
	assert(replaceFile(dir+"/folio-collections.tsv","C\tFirst\nG\tmissing.nds"));
	Collections lists;
	assert(!lists.read(dir));
	puts("PASS 44.1/48 kHz decoding, loop, session handoff, bad files, power clips, reset and partial collections");
}
