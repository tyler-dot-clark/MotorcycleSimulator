// Offline orthographic renderer for Flint County. Compiled only by BakeCountyAtlas.ps1.
// Source coordinates in metres. All decoration is world seeded across tile boundaries.
#include <turbojpeg.h>
#include <cmath>
#include <vector>
#include <fstream>
#include <string>
#include <algorithm>
#include <atomic>
#include <thread>
#include <iostream>
#include <filesystem>
#include <mutex>

namespace aerial {
using namespace std;
using byte8=unsigned char;
constexpr int Width=12288, Half=6144, Core=768, Pad=2, Tile=Core+2*Pad;
struct Color { float r,g,b;
	Color operator*(float s)const{return {r*s,g*s,b*s};}
	Color operator+(Color v)const{return {r+v.r,g+v.g,b+v.b};}
};
struct Pixel{byte8 r,g,b;};
struct Point{float x,y,z;};
struct Object{ Point a,b,c,d; byte8 blue,green,red,type; };
static_assert(sizeof(Object)==52);
struct Land{float h,w;};
Land ground[4097][4097];
vector<Object> bins[64][64];
vector<Object> paint;
bool paved[64][64];
string folder;
mutex catalogLock;
vector<string> catalog;
float sat(float a){return clamp(a,0.f,1.f);}
float mix(float a,float b,float k){return a+(b-a)*k;}
float smooth(float a){a=sat(a);return a*a*(3-2*a);}
float rnd(int x,int y){
	unsigned h=x*0x1f123bb5u+y*0x98dbff17u;
	h^=h>>16; h*=0x7feb352d; h^=h>>15; h*=0x846ca68b; h^=h>>16;
	return float(h>>8)*(1.f/16777216);
}
float noise(float x,float y){
	int i=int(floorf(x)),j=int(floorf(y));
	float u=smooth(x-i),v=smooth(y-j);
	return mix(mix(rnd(i,j),rnd(i+1,j),u),mix(rnd(i,j+1),rnd(i+1,j+1),u),v);
}
Land sample(float x,float y){
	float u=clamp((x+Half)/3,0.f,4095.999f),v=clamp((y+Half)/3,0.f,4095.999f);
	int i=int(u),j=int(v);u-=i;v-=j;
	auto a=ground[j][i],b=ground[j][i+1],c=ground[j+1][i],d=ground[j+1][i+1];
	return {mix(mix(a.h,b.h,u),mix(c.h,d.h,u),v),mix(mix(a.w,b.w,u),mix(c.w,d.w,u),v)};
}
int bin(float x){return clamp(int((x+Half)/192),0,63);}
void read(){
	ifstream f("Saved/Atlas22.bin",ios::binary);
	if(!f.read((char*)ground,sizeof ground)) throw runtime_error("Missing survey");
	Object o;
	while(f.read((char*)&o,sizeof o)){
		// Long strips can span several bins. Keep the small list independent
		// of the anchor vertex and shade it after the receiving deck.
		if(o.type==6){paint.push_back(o);continue;}
		auto a=o.a,b=o.b,c=o.c,d=o.d;
		if(o.type==3 || o.type==4) b=c=d=a;
		float x=min({a.x,b.x,c.x,d.x}),y=min({a.y,b.y,c.y,d.y});
		float r=max({a.x,b.x,c.x,d.x}),s=max({a.y,b.y,c.y,d.y});
		if(x>Half || y>Half || r<-Half || s<-Half) continue;
		if(o.type==1){
			for(int j=bin(a.y-88);j<=bin(a.y+88);j++)
			for(int i=bin(a.x-88);i<=bin(a.x+88);i++)paved[j][i]=true;
		}
		bins[bin(a.y)][bin(a.x)].push_back(o);
	}
}
void save(string key,const vector<Pixel>& pixels,int w,int quality){
	tjhandle h=tjInitCompress();
	unsigned char* jpg=nullptr; unsigned long len=0;
	if(tjCompress2(h,(const byte8*)pixels.data(),w,0,w,TJPF_RGB,&jpg,&len,TJSAMP_420,quality,TJFLAG_FASTDCT))throw runtime_error("encode");
	ofstream f(folder+"/"+key+".jpg",ios::binary);
	if(!f.write((char*)jpg,len))throw runtime_error("disk");
	tjFree(jpg); tjDestroy(h);
	lock_guard<mutex> guard(catalogLock);
	catalog.push_back(key);
}
struct Surface { float h; Color tint; float relief; int kind; };
// Field boundaries vary across the valley but remain continuous in world space.
struct Parcel {
	float u,v,edge;
	Parcel(float x,float y){
		float a=x+67*noise(x*.0019f,y*.0017f)+32*noise(x*.0037f,y*.0023f);
		float b=y+78*noise(x*.001f+67,y*.0022f)+29*noise(x*.0029f,y*.0031f);
		v=b*.0072f+a*.0013f;
		u=(a*.0053f-b*.0014f)*(.7f+.57f*rnd(int(floorf(v)),17))+rnd(7,int(floorf(v)));
		edge=min(abs(remainderf(u,1)),abs(remainderf(v,1)));
	}
};
struct Scene {
	int density,margin,n;
	float step,left,top;
	vector<Surface> data;
	float X(int i)const{return left+(i+.5f)*step;}
	float Y(int j)const{return top+(j+.5f)*step;}
	int I(float x)const{return clamp(int((x-left)*density),0,n-1);}
	int J(float y)const{return clamp(int((y-top)*density),0,n-1);}
	Scene(int level,int tx,int ty){
		density=1<<(level-4);step=1.f/density;
		margin=32*density+Pad;n=Core+margin*2;
		left=tx*Core*step-Half-margin*step; top=ty*Core*step-Half-margin*step;
		data.resize(n*n);
		for(int j=0;j<n;++j) for(int i=0;i<n;++i){
			const float x=X(i),y=Y(j);
			auto l=sample(x,y);
			auto& p=data[j*n+i];
			p={l.h,{},1,0};
			if(l.h< -6 && abs(x)<620){
				p.h=-6; p.kind=5;
				// Broad current, fine broken reflections and a shallow shelf. All
				// coordinates are in survey metres, including across detail levels.
				float shoal=smooth((l.h+9.7f)*.28f);
				float u=x+31*noise(x*.013f,y*.016f),v=y+27*noise(x*.018f+37,y*.009f);
				float drift=noise(u*.018f+v*.006f,v*.011f);
				float eddy=noise(u*.068f,v*.061f);
				float glint=noise(x*.34f+y*.17f,y*.57f-x*.32f+eddy);
				p.tint=Color{15,49,58}+Color{58,52,24}*shoal+Color{20,31,20}*drift
					+Color{8,10,7}*eddy+Color{12,13,14}*(glint*glint);
				continue;
			}
			// Broad NE ridges use the surveyed relief rather than screen gradients.
			float spread=12+35*smooth((max(abs(x),abs(y))-3400)*.0009f);
			float dx=(sample(x+spread,y).h-sample(x-spread,y).h)*12/spread;
			float dy=(sample(x,y+spread).h-sample(x,y-spread).h)*12/spread;
			float shade=(dx*.77f+dy*.64f)/sqrtf(576+dx*dx+dy*dy);
			p.relief=clamp(.94f+shade*1.54f,.39f,1.42f);
			float h=noise(x*.009f,y*.009f), m=noise(x*.068f,y*.068f);
			float wood=sat(l.w*1.36f+smooth(l.h*.028f)*.47f+.12f*(m-.5f));
			Parcel parcel(x,y);
			float u=parcel.u,v=parcel.v;
			int ix=int(floorf(u)),iy=int(floorf(v));
			float crop=rnd(ix,iy), along=crop>.58f?u:v;
			float stripe=.034f+.038f*(rnd(int(floorf(along*15)),iy)-.5f)
				+(.009f+.028f*h)*sinf((along-floorf(along))*(211+crop*184)+1.4f*m);
			float bank=smooth(parcel.edge*51);
			Color grass=Color{114,137,67}*(.70f+crop*.28f)+Color{76,26,21}*smooth((crop-.40f)*2);
			grass=grass*(.73f+.22f*bank+stripe+.24f*(h-.5f)+.10f*(m-.5f));
			Color scrub=Color{45,64,32}+Color{44,46,7}*h;
			p.tint=grass*(1-wood)+scrub*wood;
			float rock=smooth((dx*dx+dy*dy-86)*.008f)*sat((m+h-.96f)*4);
			p.tint=p.tint*(1-rock)+Color{148,143,111}*rock;
			if(l.h< -4.9f) p.tint=Color{139,121,77}*(.6f+.5f*m);
		}
		// Draw surveyed surfaces before vegetation so roadside canopy cannot hide a route.
		for(int pass=0;pass<2;pass++){
			for(int row=bin(top-70);row<=bin(Y(n)+70);++row)
			for(int col=bin(left-70);col<=bin(X(n)+70);++col)
			for(auto& o:bins[row][col]){
				auto a=o.a;
				if(pass==1){
					if(o.type==3 && a.x>left-10 && a.x<X(n)+10 && a.y>top-10 && a.y<Y(n)+10)
						crown(a.x,a.y,o.b.x,.33f);
					continue;
				}
				if(o.type==3)continue;
				Color colr={float(o.red),float(o.green),float(o.blue)};
				if(o.type==4){
					float r=hypotf(o.b.x,o.b.y);
					for(int j=J(a.y-r);j<=J(a.y+r);j++) for(int i=I(a.x-r);i<=I(a.x+r);i++){
						auto& p=data[j*n+i];
						if(a.z>p.h && hypotf(X(i)-a.x,Y(j)-a.y)<=r)p={a.z,colr,1,2};
					}
				}else{
					if(o.type==1 && o.red<174) colr=colr*.76f+Color{53,49,44};
					if(o.type==2 && o.green>o.red*1.35f && o.blue>o.red*1.15f && a.z<1.5f)
						colr=Color{73,99,40}*(.92f+.18f*noise(a.x,a.y));
					tri(a,o.b,o.c,colr,o.type);tri(a,o.c,o.d,colr,o.type);
				}
			}
		}
		for(const auto& strip:paint)marking(strip);
		// A mown verge eases fields and supplemental crowns away from asphalt and roofs.
		vector<int> distance(n*n,999);
		for(int j=1;j<n-1;j++)for(int i=1;i<n-1;i++){
			int k=j*n+i;
			if(data[k].kind==1 || data[k].kind==2)distance[k]=0;
			else distance[k]=min(distance[k-1],distance[k-n])+1;
		}
		for(int j=n-2;j>=1;j--)for(int i=n-2;i>=1;i--){
			int k=j*n+i;
			int d=distance[k]=min(distance[k],min(distance[k+1],distance[k+n])+1);
			if(data[k].kind==0 && d<8*density){
				float m=noise(.4f*X(i),.4f*Y(j)),knee=smooth((d*step-m*2)*.17f);
				data[k].tint=data[k].tint*knee+Color{127,139,72}*((.67f+.43f*m)*(1-knee));
			}
		}
		// Fill gaps in the view-dependent forest instances, seeded by canopy cover.
		const float space=4.05f;
		for(int j=int(floorf((top-10)/space));j*space<Y(n)+10;j++)
		for(int i=int(floorf((left-10)/space));i*space<X(n)+10;i++){
			float x=(i+rnd(i,j))*space,y=(j+rnd(j+57,i))*space;
			if(distance[J(y)*n+I(x)]<7*density)continue;
			auto l=sample(x,y);
			if(l.h<-4.7f)continue;
			float q=noise(x*.035f,y*.035f);
			float weight=l.w*1.22f+smooth(l.h/35.f)*.48f+.33f*(q-.5f);
			float edge=Parcel(x,y).edge;
			if(edge<.022f && q>.46f) weight=max(weight,.57f);
			if(rnd(i+71,j+17)>weight-.072f)continue;
			crown(x,y,7+6*rnd(i-4,j+37)+4*q,.36f);
		}
	}
	void marking(const Object& o){
		const float x0=(o.a.x+o.d.x)*.5f,y0=(o.a.y+o.d.y)*.5f;
		const float x1=(o.b.x+o.c.x)*.5f,y1=(o.b.y+o.c.y)*.5f;
		const float pad=step+.2f;
		if(max(x0,x1)<left-pad || min(x0,x1)>X(n)+pad ||
		   max(y0,y1)<top-pad || min(y0,y1)>Y(n)+pad)return;
		const float length=hypotf(x1-x0,y1-y0);
		if(length<.001f)return;
		const float dx=(x1-x0)/length,dy=(y1-y0)/length;
		// Keep the thin instrument lines legible below one pixel. Fade
		// both sides and both ends, including joints of the 40 m circle.
		const float width=max(.8f*step,hypotf(o.a.x-o.d.x,o.a.y-o.d.y));
		const Color tint={float(o.red),float(o.green),float(o.blue)};
		for(int j=J(min(y0,y1)-pad);j<=J(max(y0,y1)+pad);++j)
		for(int i=I(min(x0,x1)-pad);i<=I(max(x0,x1)+pad);++i){
			auto& p=data[j*n+i];
			if(p.kind!=1 || abs(p.h-o.a.z)>.1f)continue;
			const float x=X(i)-x0,y=Y(j)-y0;
			const float along=x*dx+y*dy,across=abs(x*dy-y*dx);
			const float k=sat(.5f+(.5f*width-across)*density)*sat(.5f+min(along,length-along)*density);
			p.tint=p.tint*(1-k)+tint*k;
		}
	}
	void tri(Point a,Point b,Point c,Color color,int type){
		const float xx=b.x-a.x,xy=b.y-a.y,yx=c.x-a.x,yy=c.y-a.y,det=xx*yy-xy*yx;
		if(abs(det)<1e-6f)return;
		float dx=((b.z-a.z)*yy-(c.z-a.z)*xy)/det,dy=((c.z-a.z)*xx-(b.z-a.z)*yx)/det;
		color=color*clamp(.99f+.38f*(dx+dy),.58f,1.28f);
		int i0=I(min({a.x,b.x,c.x})),i1=I(max({a.x,b.x,c.x}));
		int j0=J(min({a.y,b.y,c.y})),j1=J(max({a.y,b.y,c.y}));
		for(int j=j0;j<=j1;j++)for(int i=i0;i<=i1;i++){
			float x=X(i)-a.x,y=Y(j)-a.y,s=(x*yy-y*yx)/det,t=(y*xx-x*xy)/det;
			if(s<-.0001f || t<-.0001f || s+t>1.0001f)continue;
			float h=a.z+dx*x+dy*y;
			Surface& p=data[j*n+i];
			if(h>=p.h-.0001f || (!p.kind && h>p.h-.4f))p={h,color,1,type};
		}
	}
	void crown(float x,float y,float height,float aspect){
		const float r=clamp(height*aspect,.5f,6.4f);
		if(x+r<left||x-r>X(n)||y+r<top||y-r>Y(n))return;
		float h=sample(x,y).h;
		if(h<-5.f)return;
		float seed=rnd(int(x*16),int(y*16));
		float season=noise(x*.011f,y*.014f);
		Color base=Color{40,66,30}+Color{43,37,6}*seed+Color{44,19,-5}*(noise(x*.033f,y*.033f)-.44f)
			+Color{51,30,-4}*(season-.49f);
		int i0=I(x-r),i1=I(x+r),j0=J(y-r),j1=J(y+r);
		for(int j=j0;j<=j1;j++)for(int i=i0;i<=i1;i++){
			auto& p=data[j*n+i];
			if(p.kind && p.kind!=3)continue;
			float u=(X(i)-x)/r,v=(Y(j)-y)/r;
			float a=noise(X(i)*.72f+seed,Y(j)*.72f),b=rnd(int(floorf(X(i)*4)),int(floorf(Y(j)*4)));
			float d=.81f-u*u-v*v+.46f*(a-.5f)+.20f*(b-.5f);
			if(d<=0)continue;
			float z=h+height+(sqrtf(d)-1)*r*1.16f+(a-.5f)*1.7f+.57f*(b-.5f);
			if(z<p.h)continue;
			p.kind=3;p.h=z;
			p.tint=base*(.84f+.27f*sqrtf(d)+.34f*(a-.5f)+.33f*(b-.5f)-.19f*(u+v));
		}
	}
	Pixel render(int i,int j){
		const auto* p=&data[j*n+i];
		const bool leaf=p->kind==3;
		// Soft directional occlusion from a constant north-west sun plus skylight.
		float z=p->h,shadow=0;
		// Treat crowns as a porous upper layer. Spread the ground samples with
		// distance to keep gaps between ray steps from imprinting on fields.
		const int rays=leaf?1:3;
		for(int ray=0;ray<rays;ray++){
			float occlusion=0;
			float slope=.66f+(leaf?0.f:(ray-1)*.074f);
			for(int k=1;k<=30*density;k+=leaf?1+k/4:1+k/10){
				const auto& q=p[-k-int(k*slope+.5f)*n];
				float m=k*step, a=q.h-z-m*.77f;
				if(a<=0)continue;
				float cover=sat(a/(.52f+m*(leaf?.083f:.145f)));
				if(!leaf && q.kind==3)cover*=.85f-.50f*smooth((a-3.f)*.105f);
				occlusion=max(occlusion,cover);
				if(occlusion>=1)break;
			}
			shadow+=occlusion/rays;
		}
		float dx=p[1].h-p[-1].h,dy=p[n].h-p[-n].h;
		float fac=leaf?clamp(.97f+.29f*(dx+.66f*dy)/sqrtf(step*step+.23f*(dx*dx+dy*dy)),.65f,1.52f):1;
		float sun=sat(1-shadow);
		if(p->kind==1) sun=.38f+.62f*sun;
		float ao=0;
		int t=density*2;
		for(int off:{t,-t,n*t,-n*t})ao+=sat((p[off].h-z)*.28f);
		float grain=rnd(int(floorf(X(i)*4)),int(floorf(Y(j)*4)))-.5f;
		Color c=p->tint;
		float lit=p->relief*fac*(1-.079f*ao)*(1+grain*(leaf?.22f:.125f));
		float f=lit*(.39f+.74f*sun);
		c={c.r*f*(.74f+.37f*sun),c.g*f,c.b*f*(1.2f-.32f*sun)};
		if(leaf)c=c+Color{13,8,0}*sat(f-1);
		auto ch=[](float v){return (byte8)clamp(int(v+.5f),0,255);};
		return {ch(c.r+3),ch(c.g+7),ch(c.b+12)};
	}
};
vector<Pixel> base(Width*Width);
struct Job{int l,x,y;};
string key(Job j){return "t_"+to_string(j.l)+"_"+to_string(j.x)+"_"+to_string(j.y);}
void produce(Job job,bool draft=false){
	int x=job.x*Core,y=job.y*Core;
	Scene scene(job.l,job.x,job.y);
	vector<Pixel> out(Tile*Tile);
	int m=scene.margin-Pad;
	for(int j=0;j<Tile;j++)
	for(int i=0;i<Tile;i++){
		auto p=scene.render(i+m,j+m);
		out[j*Tile+i]=p;
		if(job.l==4 && i>=Pad && i<Tile-Pad && j>=Pad && j<Tile-Pad)base[(y+j-Pad)*Width+x+i-Pad]=p;
	}
	save(key(job),out,Tile,job.l==6?85:job.l==5?77:72);
}
void pyramid(){
	for(int L=3;L>=1;L--){
		int n=Core<<L;
		for(int j=0;j<n;j++)for(int i=0;i<n;i++){
			auto p=&base[(j*2)*n*2+i*2];
			auto q=p+2*n;
			base[j*n+i]={(byte8)((p->r+p[1].r+q->r+q[1].r+2)/4),(byte8)((p->g+p[1].g+q->g+q[1].g+2)/4),(byte8)((p->b+p[1].b+q->b+q[1].b+2)/4)};
		}
		if(L==1){save("overview",base,n,94);break;}
		for(int y=0;y<n;y+=Core)for(int x=0;x<n;x+=Core){
			vector<Pixel> out(Tile*Tile);
			for(int j=0;j<Tile;j++)for(int i=0;i<Tile;i++)
				out[j*Tile+i]=base[clamp(y+j-Pad,0,n-1)*n+clamp(x+i-Pad,0,n-1)];
			save(key({L,x/Core,y/Core}),out,Tile,91);
		}
	}
}
bool nearRoad(int x,int y,int size){
	const int border=size==1 ? 0:1;
	for(int j=max(0,y*size-border);j<min(64,y*size+size+border);j++)
	for(int i=max(0,x*size-border);i<min(64,x*size+size+border);i++)
		if(paved[j][i])return true;
	return false;
}
}
int main(int argc,char** argv){
	using namespace aerial;
	if(argc!=2)return 1;
	bool preview=string(argv[1])=="preview";
	folder=preview?"Saved/AtlasDraft":"Content/Atlas/v1";
	filesystem::create_directories(folder);
	read();
	if(preview){
		for(Job job:vector<Job>{{4,8,7},{4,9,8},{6,26,32},{5,12,15},{5,15,15},{6,53,33},
				{4,8,8},{6,32,32},{6,32,33},{6,32,34},{6,32,35},{6,33,34},{6,33,35}})produce(job);
		return 0;
	}
	vector<Job> jobs;
	for(int l=4;l<=6;l++)
	for(int j=0;j<(1<<l);j++)for(int i=0;i<(1<<l);i++){
		if(l>4 && !nearRoad(i,j,64>>l))continue;
		jobs.push_back({l,i,j});
	}
	cout<<jobs.size()<<" terrain tiles"<<endl;
	atomic<size_t> next=0;
	vector<thread> pool;
	for(int t=0;t<4;t++)pool.emplace_back([&](){
		for(size_t i=next++;i<jobs.size();i=next++){
			produce(jobs[i]);
			if(i%100==0)cout<<i<<" / "<<jobs.size()<<endl;
		}
	});
	for(auto& t:pool)t.join();
	pyramid();
	sort(catalog.begin(),catalog.end());
	ofstream list(folder+"/catalog.txt");
	for(auto& k:catalog)list<<k<<"\n";
	for(auto id:{"valley-store","fire-tower","canoe-landing","old-mill","milltown","lookout-dam","flint-river-motor-works"})list<<id<<"\n";
	cout<<"Atlas complete"<<endl;
}
