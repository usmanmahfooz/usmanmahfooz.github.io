// Original motion-design timing study. Linux/macOS: g++ -std=c++20 -O2 title-timing.cpp -o title-timing
// Output: raw RGB24 frames, 1280x720, 30 fps, 150 frames. Use FFmpeg to encode.
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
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
void blend(int x,int y,Color c,float a=1){if(x<0||x>=W||y<0||y>=H||a<=0)return;auto*p=&canvas[(y*W+x)*3];p[0]=uint8_t(p[0]*(1-a)+c.r*a);p[1]=uint8_t(p[1]*(1-a)+c.g*a);p[2]=uint8_t(p[2]*(1-a)+c.b*a);}
void rect(float x,float y,float w,float h,Color c,float a=1){if(w<=0||h<=0)return;int l=std::max(0,int(std::floor(x))),r=std::min(W,int(std::ceil(x+w))),t=std::max(0,int(std::floor(y))),b=std::min(H,int(std::ceil(y+h)));for(int j=t;j<b;j++){float ay=std::clamp(std::min(float(j+1),y+h)-std::max(float(j),y),0.f,1.f);for(int i=l;i<r;i++){float ax=std::clamp(std::min(float(i+1),x+w)-std::max(float(i),x),0.f,1.f);blend(i,j,c,a*ax*ay);}}}
float textWidth(const std::string&s,float size,float stretch=1){float n=0;for(char ch:s)n+=ch==' '?4:6;return (n-1)*size*stretch;}
void text(const std::string&s,float x,float y,float size,Color c,float stretch=1,float a=1){for(char ch:s){if(ch==' '){x+=4*size*stretch;continue;}auto it=glyphs.find(ch);if(it==glyphs.end())continue;for(int row=0;row<7;row++)for(int col=0;col<5;col++)if(it->second[row][col]=='1')rect(x+col*size*stretch,y+row*size,size*stretch-.35f,size-.35f,c,a);x+=6*size*stretch;}}
float ease(float t){t=std::clamp(t,0.f,1.f);return t*t*(3.f-2.f*t);}
constexpr Color gold{230,201,158},white{244,241,233},mute{149,145,139},fault{227,119,102},good{141,208,182};
void panel(int x,const std::string&label,const std::string&sub,Color color){rect(x,148,590,400,{51,48,46});rect(x+1,149,588,398,{19,20,22});rect(x+1,149,588,3,color);text(label,x+24,171,3.0,color);text(sub,x+24,204,2.2,mute);rect(x+24,247,542,1,{56,54,50});rect(x+24,484,542,1,{56,54,50});}
void title(int x,float t,bool hold){const std::string wording="STYLE ATLAS";float settle=hold?1.f:1.55f;float endHold=hold?4.1f:1.8f;float width=.36f+.64f*ease(t/settle);float alpha=ease(t/.32f);if(t>endHold){float p=ease((t-endHold)/(hold?.65f:.67f));alpha*=1-p;width*=1-.60f*p;}float size=8.0f;float cx=x+295;float px=cx-textWidth(wording,size,width)/2.f;float py=335; // identical text, stationary camera
 for(int d=7;d>=1;--d)text(wording,px+d*.4f,py+d*.8f,size,{87,69,45},width,alpha*.75f);
 text(wording,px,py,size,white,width,alpha);rect(x+24,497,542,4,{52,52,53});rect(x+24,497,542*(t/5.f),4,hold?good:fault);text(hold?"HOLD 3.10 S":"HOLD 0.25 S",x+24,513,2.3,hold?good:fault);}
int main(){for(int y=0;y<H;y++)for(int x=0;x<W;x++){float d=std::exp(-2.5f*(std::pow((x-650.f)/800.f,2)+std::pow((y-250.f)/600.f,2)));blend(x,y,{13+11*d,14+10*d,17+8*d});}text("STYLE ATLAS / MOTION LAB",36,30,3.0,gold);text("TITLE TIMING",36,67,5.4,white);text("C++ / 30 FPS",1020,38,2.8,mute);panel(36,"01 / RUSHED","SLOW ENTRY / QUICK EXIT",fault);panel(654,"02 / READABLE","FAST ENTRY / LONG HOLD",good);rect(36,577,1208,1,{64,59,53});text("SAME WORDS. SAME LENGTH. DIFFERENT HOLD.",36,603,2.9,gold);text("5 SECOND STUDY",36,656,2.3,mute);base=canvas;for(int f=0;f<FRAMES;f++){canvas=base;float t=float(f)/FPS;title(36,t,false);title(654,t,true);char label[32];std::snprintf(label,sizeof(label),"%02d.%02d S",f/FPS,100*(f%FPS)/FPS);text(label,1075,603,3.0,white);if(std::fwrite(canvas.data(),1,canvas.size(),stdout)!=canvas.size())return 1;}return 0;}
