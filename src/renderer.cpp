// Rayaku: path tracer CPU. Pemakaian: rayaku scene.txt hasil.bmp lebar tinggi sampel
#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <random>
#include <string>
#include <thread>
#include <vector>
struct V{float x=0,y=0,z=0;
 V operator+(V b)const{return{x+b.x,y+b.y,z+b.z};} V operator-(V b)const{return{x-b.x,y-b.y,z-b.z};}
 V operator*(float s)const{return{x*s,y*s,z*s};} V operator*(V b)const{return{x*b.x,y*b.y,z*b.z};}
 float operator[](int i)const{return i==0?x:i==1?y:z;}};
static float dot(V a,V b){return a.x*b.x+a.y*b.y+a.z*b.z;}
static V cross(V a,V b){return{a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}
static V norm(V a){float l=std::sqrt(dot(a,a));return l>0?a*(1/l):a;}
struct Tri{V a,e1,e2,n,col;float alpha;};
struct Node{V lo,hi;int left=0,start=0,count=0;};
static std::vector<Tri> T; static std::vector<Node> N;
static void build(int id,int s,int c){
 V lo{1e30f,1e30f,1e30f},hi{-1e30f,-1e30f,-1e30f};
 for(int i=s;i<s+c;i++)for(V p:{T[i].a,T[i].a+T[i].e1,T[i].a+T[i].e2}){
  lo={std::min(lo.x,p.x),std::min(lo.y,p.y),std::min(lo.z,p.z)};
  hi={std::max(hi.x,p.x),std::max(hi.y,p.y),std::max(hi.z,p.z)};}
 N[id].lo=lo;N[id].hi=hi;
 if(c<=4){N[id].start=s;N[id].count=c;return;}
 V d=hi-lo;int ax=d.x>d.y&&d.x>d.z?0:d.y>d.z?1:2;int m=c/2;
 std::nth_element(T.begin()+s,T.begin()+s+m,T.begin()+s+c,[ax](const Tri&p,const Tri&q){
  return p.a[ax]*3+p.e1[ax]+p.e2[ax]<q.a[ax]*3+q.e1[ax]+q.e2[ax];});
 int l=(int)N.size();N.resize(l+2);N[id].left=l;
 build(l,s,m);build(l+1,s+m,c-m);}
static int hit(V o,V d,float&t){
 if(T.empty())return -1;
 V inv{1/d.x,1/d.y,1/d.z};int st[64],sp=0,best=-1;st[sp++]=0;
 while(sp){const Node&n=N[st[--sp]];float t0=0,t1=t;
  for(int k=0;k<3;k++){float a=(n.lo[k]-o[k])*inv[k],b=(n.hi[k]-o[k])*inv[k];
   if(a>b)std::swap(a,b);t0=std::max(t0,a);t1=std::min(t1,b*1.00001f);}
  if(t0>t1)continue;
  if(!n.count){st[sp++]=n.left;st[sp++]=n.left+1;continue;}
  for(int i=n.start;i<n.start+n.count;i++){const Tri&r=T[i];
   V p=cross(d,r.e2);float det=dot(r.e1,p);if(std::fabs(det)<1e-12f)continue;
   float f=1/det;V s=o-r.a;float u=dot(s,p)*f;if(u<0||u>1)continue;
   V q=cross(s,r.e1);float v=dot(d,q)*f;if(v<0||u+v>1)continue;
   float h=dot(r.e2,q)*f;if(h>0.001f&&h<t){t=h;best=i;}}}
 return best;}
static V sun{0.4f,0.3f,0.85f};static float sunPow=3,skyPow=1,expo=1;
static V sky(V d){float k=std::max(0.f,d.z);return (V{0.85f,0.88f,0.92f}*(1-k)+V{0.35f,0.55f,0.95f}*k)*skyPow;}
static float rnd(std::mt19937&g){return (g()>>8)*(1.f/16777216.f);}
static V rdir(std::mt19937&g){float z=rnd(g)*2-1,a=rnd(g)*6.2831853f,r=std::sqrt(1-z*z);return{r*std::cos(a),r*std::sin(a),z};}
static V trace(V o,V d,std::mt19937&g){
 V sum,w{1,1,1};
 for(int depth=0,pass=0;depth<5&&pass<32;){
  float t=1e30f;int i=hit(o,d,t);
  if(i<0){sum=sum+w*sky(d);break;}
  const Tri&r=T[i];V p=o+d*t;
  if(rnd(g)>r.alpha){o=p+d*0.002f;w=w*(V{1,1,1}*0.7f+r.col*0.3f);pass++;continue;}
  V n=dot(r.n,d)<0?r.n:r.n*-1;o=p+n*0.002f;w=w*r.col;
  V l=norm(sun+rdir(g)*0.01f);float c=dot(n,l);
  if(c>0){float s=1e30f;int j=hit(o,l,s);
   if(j<0||(T[j].alpha<1&&rnd(g)>T[j].alpha))sum=sum+w*V{1,0.95f,0.85f}*(c*sunPow);}
  d=norm(n+rdir(g));depth++;}
 return sum;}
static void save(const std::string&path,const std::vector<V>&acc,int W,int H,int n){
 int row=(W*3+3)&~3;unsigned size=54+row*H;unsigned char h[54]={'B','M'};
 auto put=[&](int at,unsigned v){for(int k=0;k<4;k++)h[at+k]=v>>(8*k);};
 put(2,size);put(10,54);put(14,40);put(18,W);put(22,H);h[26]=1;h[28]=24;
 std::string tmp=path+".tmp";
 {std::ofstream f(tmp,std::ios::binary);f.write((char*)h,54);std::vector<unsigned char>line(row);
  for(int y=H-1;y>=0;y--){for(int x=0;x<W;x++){V c=acc[y*W+x]*(expo/n);
    float ch[3]={c.z,c.y,c.x};
    for(int k=0;k<3;k++){float v=ch[k];v=(v*(2.51f*v+0.03f))/(v*(2.43f*v+0.59f)+0.14f);
     line[x*3+k]=(unsigned char)(std::pow(std::min(1.f,std::max(0.f,v)),1/2.2f)*255+0.5f);}}
   f.write((char*)line.data(),row);}}
 std::error_code e;for(int k=0;k<20;k++){std::filesystem::rename(tmp,path,e);if(!e)break;std::this_thread::sleep_for(std::chrono::milliseconds(50));}}
int main(int argc,char**argv){
 if(argc<6){std::puts("rayaku scene.txt hasil.bmp lebar tinggi sampel");return 1;}
 std::ifstream in(argv[1]);std::string k;V eye,dir{0,1,0},up{0,0,1};float fov=45;
 auto rv=[&](V&v){in>>v.x>>v.y>>v.z;};
 auto lin=[](V c){return V{std::pow(c.x,2.2f),std::pow(c.y,2.2f),std::pow(c.z,2.2f)};};
 while(in>>k){
  if(k=="cam"){V target;rv(eye);rv(target);rv(up);in>>fov;dir=norm(target-eye);}
  else if(k=="sun"){rv(sun);sun=norm(sun);in>>sunPow>>skyPow>>expo;}
  else if(k=="tri"){Tri r;V b,c,col;rv(r.a);rv(b);rv(c);rv(col);in>>r.alpha;
   r.e1=b-r.a;r.e2=c-r.a;r.n=norm(cross(r.e1,r.e2));r.col=lin(col);T.push_back(r);}}
 if(!T.empty()){N.resize(1);build(0,0,(int)T.size());}
 int W=std::atoi(argv[3]),H=std::atoi(argv[4]),S=std::atoi(argv[5]);
 if(W<1||H<1||S<1)return 1;
 V right=norm(cross(dir,up)),top=cross(right,dir);float th=std::tan(fov*3.14159265f/360);
 std::vector<V>acc(W*H);int threads=std::max(1,(int)std::thread::hardware_concurrency()-1);
 for(int s=1;s<=S;s++){
  std::atomic<int>next{0};std::vector<std::thread>pool;
  for(int i=0;i<threads;i++)pool.emplace_back([&]{for(int y;(y=next++)<H;){
    std::mt19937 g(y*7919+s*104729);
    for(int x=0;x<W;x++){float u=(2*(x+rnd(g))/W-1)*th*W/H,v=(1-2*(y+rnd(g))/H)*th;
     acc[y*W+x]=acc[y*W+x]+trace(eye,norm(dir+right*u+top*v),g);}}});
  for(auto&t:pool)t.join();
  if(s<=4||s%8==0||s==S){save(argv[2],acc,W,H,s);std::ofstream("progress.txt")<<s<<" "<<S;}
  if(std::filesystem::exists("stop.txt"))break;}
 return 0;}
