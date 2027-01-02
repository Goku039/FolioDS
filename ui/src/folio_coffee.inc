// Included in LayoutMenu::Impl. Stay out of the tile focus order.
bool coffeeDirty=false;
folio::IntroClip introClip;
bool coffeeOpening() const {
	return coffee.phase==folio::Coffee::Intro && coffee.video && now-coffee.started<760;
}
bool coffeeClosing() const {
	return coffee.phase==folio::Coffee::Found && coffee.finished>=0 && now-coffee.finished<380;
}
void coffeeRipple(int screen) {
	// One wave crosses the hinge. Both screen coordinates share the same origin.
	const double t=std::clamp((now-coffee.started)/760.,0.,1.);
	float radius=24+864*t*t*(3-2*t);
	folio::Paper p{*m->be,s};
	auto arc=[&](float r,unsigned color) {
		for(int y=0;y<480;y+=2) {
			float dy=y+1-(screen?30:510);
			if (r<=std::fabs(dy)) continue;
			float half=std::sqrt(r*r-dy*dy);
			float a=std::max(0.f,600-half), b=std::min(640.f,600+half);
			p.rect(a,y,b-a,2,color);
		}
	};
	arc(radius,0x0b83b6); arc(radius-18,0xffd947); arc(radius-36,0xffffff);
	if (screen && t<.56) {
		float zoom=(2.f+float(std::sin(t*6.28))*1.05f)*std::min(1.,(.56-t)/.30);
		snack(600,30,zoom);
	}
}
void coffeeFade(int screen) {
	if (coffee.phase==folio::Coffee::Intro && coffee.video && screen) {
		double ms=now-coffee.started;
		float white=std::max(1.-(ms-760)/320.,1.-(coffee.duration-ms)/300.);
		if (white>0) m->be->fill(0,0,640*s,480*s,rnds::Color(1,1,1,std::min(1.f,white)));
	} else if (coffeeClosing()) {
		float x=std::clamp((now-coffee.finished)/380.,0.,1.);
		m->be->fill(0,0,640*s,480*s,rnds::Color(1,1,1,1-x*x*(3-2*x)));
	}
}
bool cupVisible() const {
	return coffee.available && m->mView==rnds::UI::HOME && play.mode==folio::PlayLog::Home &&
		rnds::themeFiles.folioDS && rnds::themeFiles.icons.count("classic-grid") && m->supportsSwitcher();
}
bool cupHit(float x,float y) const {
	return x>=570*s && x<630*s && y>=4*s && y<56*s;
}
int coffeeButton(float x,float y) const {
	if (y<372*s || y>=442*s) return 0;
	if (coffee.phase!=folio::Coffee::Found) return x>=195*s && x<445*s ? 1 : 0;
	return x>=40*s && x<220*s ? 1 : x>=240*s && x<600*s ? 2 : 0;
}
bool coffeeAction(bool open) {
	using C=folio::Coffee;
	if (coffee.phase==C::Intro) {
		introClip.clear();
		coffee.finish(play.dir,play.media.sound);
		return true;
	}
	if (coffee.phase==C::Found && open) {
		auto& media=play.media;
		media.enterMusic(play.dir,true,true);
		media.tab(folio::Media::Background);
		for (int i=0;i<media.count();++i) if (media.rows[i].id==C::id) media.pos=i;
		play.mode=folio::PlayLog::Sheet;
		folioFocus=2;
	}
	coffee.phase=C::Idle;
	return true;
}
// A wrapped burger and a striped soda, drawn on one 22 by 18 pixel grid.
// Shared by Home, the opening ripple and the Sound Studio unlock.
void snack(float cx,float cy,float k) {
 static constexpr const char* rows[]={
   "..................####",
   ".................#ww##",
   "................#w##..",
   "................#w#...",
   "............##########",
   "...........#wwwwwwwww#",
   "...........###########",
   "....######..#rRwwwRr#.",
   "..##yyyyyy###rRwwwRr#.",
   ".#yywywywyy##wrRwwwR#.",
   "#yyyyyyyyyyy#wwrRwww#.",
   "#ooooooooooo#RwwrRww#.",
   ".###########.#RwwrR#..",
   "#ggGgggGggGg##rRwwr#..",
   "#bbbbyybbbbb##rrRrr#..",
   ".#oooyooooo#.#ddddd#..",
   ".#yyyyyyyyy#.#######..",
   "..#########..........."
 };
 auto color=[](char c)->unsigned{
  switch(c){
   case 'w':return 0xfff9e9; case 'r':return 0xd1373d; case 'R':return 0xff574a;
   case 'y':return 0xffbf51; case 'o':return 0xd67b32; case 'd':return 0x9f2a39;
   case 'g':return 0x64ad42; case 'G':return 0xb4dc4b; case 'b':return 0x783829;
   default:return 0x283448;
  }
 };
 float unit=k*s;
 auto X=[&](int i){return std::round(cx*s+(i-11)*unit);};
 auto Y=[&](int j){return std::round(cy*s+(j-9)*unit);};
 for(int j=0;j<18;j++)for(int i=0;i<22;){
   char c=rows[j][i];int end=i+1;
   while(end<22&&rows[j][end]==c)++end;
   if(c!='.'&&X(end)>X(i)&&Y(j+1)>Y(j))
    m->be->fill(X(i),Y(j),X(end)-X(i),Y(j+1)-Y(j),rnds::Color::hex(color(c)));
   i=end;
 }
}
// Use the same DS keycap as the rest of Classic. Cache each caption at
// device resolution and centre the *visible* disk + gap + ink as a unit.
struct CupCaption {
	rnds::TexPtr tex;
	int left=0, right=0;
	float inkY=0;
};
std::map<std::string,CupCaption> cupCaptions;
void drawCupButton(int x,int w,char key,const char* caption) {
	folio::Paper{*m->be,s}.panel(x,372,w,70,0xf0f1f3);
	auto& c=cupCaptions[caption];
	if (!c.tex) {
		rnds::TextStyle style; style.font=font("nds"); style.size=33;
		if (!style.font) return;
		auto l=rnds::layoutEllipsis(rnds::utf8to32(caption),style,w-60);
		auto raster=rnds::renderLine(l,style,s,style.font->ascent(style.size));
		auto& b=raster.bmp;
		if (b.empty() || !b.alpha) return;
		c.left=b.w; c.right=0;
		for (int y=0;y<b.h;++y) for (int i=0;i<b.w;++i)
			if (b.px[y*b.w+i]>=128) {
				c.left=std::min(c.left,i);
				c.right=std::max(c.right,i+1);
			}
		if (c.right<=c.left) return;
		c.inkY=folio::inkCenterY(b);
		c.tex=m->be->upload(b,true);
		if (!c.tex) return;
	}
	const int dot=std::lround(2*s), radius=std::lround(15*s);
	const int diameter=2*radius+(dot&1), gap=std::lround(10*s);
	const float midY=(std::round(372*s)+std::round(442*s))*.5f;
	const float midX=(std::round(x*s)+std::round((x+w)*s))*.5f;
	const int left=std::lround(midX-(diameter+gap+c.right-c.left)*.5f);
	folio::keycap(*m->be,key,left+radius,std::round(midY-(dot&1)*.5f),s);
	m->be->draw(c.tex,left+diameter+gap-c.left,std::round(midY-c.inkY),
		c.tex->w,c.tex->h,rnds::Color::hex(0x243746));
}
void drawCoffee(int screen) {
	using C=folio::Coffee;
	folio::Paper p{*m->be,s};
	const int ink=0x243746, blue=0x55778e;
	auto line=[&](const std::string& msg,float x,float y,int size,int w,unsigned rgb) {
		auto f=font("nds");
		if (!f) return;
		rnds::TextStyle style; style.font=f; style.size=size;
		auto l=rnds::layoutEllipsis(rnds::utf8to32(msg),style,w);
		drawLine(l,style,f->ascent(size),x-l.width/2,y,rnds::Color::hex(rgb),true);
	};
	bool intro=coffee.phase==C::Intro, found=coffee.phase==C::Found;
	double ms=std::max(0.,now-coffee.started);
	if (!screen) {
		if (intro && coffee.video && introClip.draw(*m->be,s,std::max(0.,ms-coffee.leadMs))) return;
		p.rect(0,0,640,480,0x182835);
		p.rect(0,0,640,5,0x71b9c1);
		p.rect(0,475,640,5,0x71b9c1);
		float t=intro?std::min(1.,ms/460.):1;
		snack(320,150-180*(1-t)*(1-t),9);
		if (!intro || ms>420) {
			std::string title="Retro Game Corps";
			if (intro) title.resize(std::min(title.size(),size_t((ms-420)/58)));
			line(title,320,280,58,600,0xffffff);
		}
		if (!intro || ms>1550) {
			p.rect(180,330,280,3,0x71b9c1);
			line("My First Day at the Retro Game Corps",320,374,28,610,0xf7f9ff);
			line("Our Ghosts",320,415,26,440,0x9fdae1);
		}
		return;
	}
	p.grid();
	p.rect(0,0,640,54,blue);
	line("Folio DS",320,27,32,600,0xffffff);
	if (intro) {
		p.panel(48,115,544,180,0xf8fafb);
		line("Grab a snack and a drink.",320,176,37,510,ink);
		line("Let's play some games.",320,232,32,510,blue);
		p.rect(80,320,480,7,0xc8d4da);
		p.rect(80,320,480*std::min(1.,ms/coffee.duration),7,blue);
		drawCupButton(195,250,'B',"Skip");
	} else if (found) {
		p.panel(30,98,580,220,0xf8fafb);
		line("You found a secret track!",320,157,38,546,ink);
		line("You should probably check",320,225,31,540,ink);
		line("Sound Studio  >  Background",320,270,33,540,blue);
		drawCupButton(40,180,'B',"Home"); drawCupButton(240,360,'A',"Sound Studio");
	} else {
		line("Could not unlock the track.",320,183,36,590,ink);
		line("Check TF1 and try again.",320,235,32,590,blue);
		drawCupButton(195,250,'B',"Home");
	}
}
