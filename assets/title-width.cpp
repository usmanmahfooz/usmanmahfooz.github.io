// Original C++ style study, based on the repository's prior original title-timing example.
// g++ -std=c++20 -O2 title-width.cpp -o title-width
// Emits 150 RGB24 frames at 1280x720, 30 fps. No audio.
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <map>
#include <string>
#include <vector>
constexpr int W=1280,H=720,FPS=30,FRAMES=150;
struct Color { float r,g,b; };
using Glyph=std::array<const char*,7>;
const std::map<char,Glyph> glyphs={
 {'A',{"01110","10001","10001","11111","10001","10001","10001"}},
 {'B',{"11110","10001","10001","11110","10001","10001","11110"}},
 {'C',{"01111","10000","10000","10000","10000","10000","01111"}},
 {'D',{"11110","10001","10001","10001","10001","10001","11110"}},
 {'E',{"11111","10000","10000","11110","10000","10000","11111"}},
 {'F',{"11111","10000","10000","11110","10000","10000","10000"}},
 {'G',{"01111","10000","10000","10111","10001","10001","01111"}},
 {'H',{"10001","10001","10001","11111","10001","10001","10001"}},
 {'I',{"11111","00100","00100","00100","00100","00100","11111"}},
 {'J',{"00111","00010","00010","00010","00010","10010","01100"}},
 {'K',{"10001","10010","10100","11000","10100","10010","10001"}},
 {'L',{"10000","10000","10000","10000","10000","10000","11111"}},
 {'M',{"10001","11011","10101","10101","10001","10001","10001"}},
 {'N',{"10001","11001","10101","10011","10001","10001","10001"}},
 {'O',{"01110","10001","10001","10001","10001","10001","01110"}},
 {'P',{"11110","10001","10001","11110","10000","10000","10000"}},
 {'Q',{"01110","10001","10001","10001","10101","10010","01101"}},
 {'R',{"11110","10001","10001","11110","10100","10010","10001"}},
 {'S',{"01111","10000","10000","01110","00001","00001","11110"}},
 {'T',{"11111","00100","00100","00100","00100","00100","00100"}},
 {'U',{"10001","10001","10001","10001","10001","10001","01110"}},
 {'V',{"10001","10001","10001","10001","10001","01010","00100"}},
 {'W',{"10001","10001","10001","10001","10101","11011","10001"}},
 {'X',{"10001","10001","01010","00100","01010","10001","10001"}},
 {'Y',{"10001","10001","01010","00100","00100","00100","00100"}},
 {'Z',{"11111","00001","00010","00100","01000","10000","11111"}},
 {'0',{"01110","10001","10011","10101","11001","10001","01110"}},
 {'1',{"00100","01100","00100","00100","00100","00100","01110"}},
 {'2',{"01110","10001","00001","00010","00100","01000","11111"}},
 {'3',{"11110","00001","00001","01110","00001","00001","11110"}},
 {'4',{"00010","00110","01010","10010","11111","00010","00010"}},
 {'5',{"11111","10000","10000","11110","00001","00001","11110"}},
 {'6',{"01110","10000","10000","11110","10001","10001","01110"}},
 {'7',{"11111","00001","00010","00100","01000","01000","01000"}},
 {'8',{"01110","10001","10001","01110","10001","10001","01110"}},
 {'9',{"01110","10001","10001","01111","00001","00001","01110"}},
 {'.',{"00000","00000","00000","00000","00000","00000","00100"}},
 {'+',{"00000","00100","00100","11111","00100","00100","00000"}},
 {'/',{"00001","00001","00010","00100","01000","10000","10000"}}
};
std::vector<uint8_t> canvas(W*H*3),base;
int clipL=0,clipR=W;
void blend(int x,int y,Color c,float a=1){if(x<0||x>=W||y<0||y>=H||a<=0)return;auto*p=&canvas[(y*W+x)*3];p[0]=uint8_t(p[0]*(1-a)+c.r*a);p[1]=uint8_t(p[1]*(1-a)+c.g*a);p[2]=uint8_t(p[2]*(1-a)+c.b*a);}
void rect(float x,float y,float w,float h,Color c,float a=1){if(w<=0||h<=0)return;int l=std::max(clipL,int(std::floor(x))),r=std::min(clipR,int(std::ceil(x+w))),t=std::max(0,int(std::floor(y))),b=std::min(H,int(std::ceil(y+h)));for(int j=t;j<b;j++){float ay=std::clamp(std::min(float(j+1),y+h)-std::max(float(j),y),0.f,1.f);for(int i=l;i<r;i++){float ax=std::clamp(std::min(float(i+1),x+w)-std::max(float(i),x),0.f,1.f);blend(i,j,c,a*ax*ay);}}}
float textWidth(const std::string&s,float size,float stretch=1){float n=0;for(char ch:s)n+=ch==' '?4:6;return (n-1)*size*stretch;}
void text(const std::string&s,float x,float y,float size,Color c,float stretch=1,float a=1){for(char ch:s){if(ch==' '){x+=4*size*stretch;continue;}auto it=glyphs.find(ch);if(it==glyphs.end())continue;for(int row=0;row<7;row++)for(int col=0;col<5;col++)if(it->second[row][col]=='1')rect(x+col*size*stretch,y+row*size,size*stretch-.35f,size-.35f,c,a);x+=6*size*stretch;}}

// Both panels use the same words, center, time curve and vertical glyph size.
// Only the width cap differs. The panels clip at the same safe-area edge.
constexpr float CELL=8.f, SAFE=510.f;
constexpr Color gold{230,201,158},white{244,241,233},mute{149,145,139},fault{227,119,102},good{141,208,182};
float desired(float t){return .45f+.95f*(.5f-.5f*std::cos(2.f*float(3.141592653589793)*t/5.f));}
void panel(int x,const std::string&label,const std::string&sub,Color c){
 rect(x,156,590,379,{44,46,49});rect(x+1,157,588,377,{19,20,22});
 rect(x+1,157,588,3,c); text(label,x+24,180,3.0,c);text(sub,x+24,219,2.25,mute);
 rect(x+40,274,510,172,{13,14,18});
 for(int i=0;i<172;i+=10){rect(x+39,274+i,1,4,c,.65f);rect(x+550,274+i,1,4,c,.65f);}
 rect(x+40,273,510,1,{76,78,81});rect(x+40,446,510,1,{76,78,81});
 rect(x+295,278,1,164,{74,76,79},.45f);
}
void shot(int x,float t,bool capped){
 const std::string s="STYLE ATLAS";
 float raw=desired(t), baseWidth=textWidth(s,CELL), used=capped?std::min(raw,SAFE/baseWidth):raw;
 float width=baseWidth*used, cx=x+295.f, left=cx-width/2;
 // Validate every fitted frame analytically, independent of raster clipping.
 if(capped&&(left<x+40-.001f||left+width>x+550+.001f))std::abort();
 clipL=x+40;clipR=x+550; text(s,left,331,CELL,white,used); clipL=0;clipR=W;
 if(width>SAFE+.001f){rect(x+40,274,3,172,fault);rect(x+547,274,3,172,fault);}
 else{rect(x+40,274,1,172,good,.8f);rect(x+549,274,1,172,good,.8f);}
 char v[48];std::snprintf(v,sizeof(v),"TITLE %.0f PX / SAFE 510",width);
 text(v,x+24,470,2.6,width>SAFE+.001f?fault:good);
 text(width>SAFE+.001f?"CLIPPED":"FITS",x+24,503,3,width>SAFE+.001f?fault:good);
}
int main(){
 for(int y=0;y<H;y++)for(int x=0;x<W;x++){
  float d=std::exp(-2.5f*(std::pow((x-650.f)/800.f,2)+std::pow((y-250.f)/600.f,2)));
  blend(x,y,{13+11*d,14+10*d,17+8*d});
 }
 text("STYLE ATLAS / MOTION LAB / 521",36,30,3.0,gold);text("VARIABLE WIDTH",36,67,5.4,white);
 text("C++ / 30 FPS",1020,38,2.8,mute);
 panel(36,"01 / UNBOUNDED","CENTERED / NO WIDTH CAP",fault);
 panel(654,"02 / RESPONSIVE","CENTERED / SAFE WIDTH CAP",good);
 rect(36,578,1208,1,{64,59,53});text("SAME WIDTH CURVE. SAME CENTER. ONE CAP.",36,608,2.9,gold);
 text("510 PX SAFE WIDTH / 5 SECOND STUDY",36,655,2.25,mute);
 base=canvas; int clipped=0;
 for(int f=0;f<FRAMES;f++){
  canvas=base;float t=float(f)/FPS;shot(36,t,false);shot(654,t,true);
  if(desired(t)*textWidth("STYLE ATLAS",CELL)>SAFE)clipped++;
  char label[32];std::snprintf(label,sizeof(label),"%02d.%02d S",f/FPS,100*(f%FPS)/FPS);
  text(label,1075,608,3.0,white);
  if(std::fwrite(canvas.data(),1,canvas.size(),stdout)!=canvas.size())return 1;
 }
 std::fprintf(stderr,"Frames: %d; uncapped title exceeds safe width in %d; capped title exceeds safe width in 0.\n",FRAMES,clipped);
 return 0;
}
