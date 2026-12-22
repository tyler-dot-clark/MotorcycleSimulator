// Offline only. Clip the finished, unbanked QT surface in double precision.
#include "FireTowerReplay.h"
#include "FireTowerResident.h"
#include <array>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <map>
#include <stdexcept>
#include "Audit.h"

namespace QT
{
using namespace FireTowerData;
using Id=std::uint32_t;
using Polygon=std::vector<Id>;

void Require(bool ok,const char* why) { if (!ok) throw std::runtime_error(why); }
struct Point { Vertex P; double S, L; };
struct Cut
{
    std::vector<Point> Points;
    // A cut on an edge is evaluated once in canonical endpoint order.
    std::map<std::array<Id,3>,Id> Cache;
    Polygon Half(const Polygon& in,Id axis,bool upper)
    {
        Polygon result;
        if (in.empty()) return result;
        const double plane=axis ? CutY : CutX;
        auto value=[&](Id i){return (axis ? Points[i].P.Y : Points[i].P.X)-plane;};
        Id i=in.back();
        for (Id j:in)
        {
            const double a=value(i),b=value(j);
            if ((a<0 && b>0) || (a>0 && b<0))
            {
                const Id u=std::min(i,j),v=std::max(i,j);
                auto entry=Cache.emplace(std::array<Id,3>{axis,u,v},Id(Points.size()));
                if (entry.second)
                {
                    const auto& p=Points[u]; const auto& q=Points[v];
                    const double t=value(u)/(value(u)-value(v));
                    auto mix=[t](double x,double y){return x+t*(y-x);};
                    Points.push_back({{axis ? mix(p.P.X,q.P.X) : plane,axis ? plane : mix(p.P.Y,q.P.Y),
                        mix(p.P.Z,q.P.Z)},mix(p.S,q.S),mix(p.L,q.L)});
                }
                result.push_back(entry.first->second);
            }
            if (upper ? b>=0 : b<=0) result.push_back(j);
            i=j;
        }
        return result;
    }
};

Vertex Delta(Vertex a,Vertex b) {return {b.X-a.X,b.Y-a.Y,b.Z-a.Z};}
Vertex Cross(Vertex u,Vertex v)
{
    return {u.Y*v.Z-u.Z*v.Y,u.Z*v.X-u.X*v.Z,u.X*v.Y-u.Y*v.X};
}
Vertex Unit(Vertex a)
{
    const double size=std::sqrt(a.X*a.X+a.Y*a.Y+a.Z*a.Z);
    Require(size>0,"degenerate frame");
    return {a.X/size,a.Y/size,a.Z/size};
}

struct Writer
{
    std::ofstream Out;
    Writer(const std::string& file,const char* magic) : Out(file,std::ios::binary)
    {
        Out.exceptions(std::ios::failbit|std::ios::badbit);
        Out.write(magic,8);
    }
    template<class T> void Array(const std::vector<T>& v)
    {
        const Id n=Id(v.size());
        Out.write(reinterpret_cast<const char*>(&n),4);
        if (n) Out.write(reinterpret_cast<const char*>(v.data()),sizeof(T)*n);
    }
};
Resident::Bytes Read(const std::string& file)
{
    std::ifstream in(file,std::ios::binary);
    Require(in.good(),"file missing");
    return Resident::Bytes(std::istreambuf_iterator<char>(in),{});
}
struct Cell
{
    Mesh Tile;
    std::vector<Id> Local;
    Id Add(Id i, const Cut& cut)
    {
        if (Local.size()<=i) Local.resize(i+1,UINT32_MAX);
        if (Local[i]!=UINT32_MAX) return Local[i];
        const auto& p=cut.Points[i];
        const auto index=Id(Tile.Vertices.size());
        Tile.Vertices.push_back(p.P);
        Tile.Stations.push_back(p.S);
        Tile.Deck.push_back({0,0,p.L});
        return Local[i]=index;
    }
    void Write(Id k)
    {
        const auto& m=Tile;
        Writer w(std::string(Names[k])+".cell","QTCELL02");
        w.Array(m.Vertices); w.Array(m.Faces); w.Array(m.Stations);
        w.Array(m.Deck); w.Array(m.Parents); w.Array(m.Bands); w.Array(m.SplitFrames);
        w.Out.close();
        std::cout<<"QT cell="<<Names[k]<<" vertices="<<m.Vertices.size()<<" faces="<<m.Faces.size()
                 <<" split="<<m.SplitFrames.size()<<"\n";
    }
};
void Build(const Mesh& m,const std::vector<double>& mask)
{
    Cut cut;
    Mesh shared;
    std::array<Cell,4> cells;
    double x0=1e9,x1=-1e9,y0=1e9,y1=-1e9;
    for (Id i=0;i<m.Vertices.size();++i)
    {
        const auto& p=m.Vertices[i];
        x0=std::min(x0,p.X); y0=std::min(y0,p.Y); x1=std::max(x1,p.X); y1=std::max(y1,p.Y);
        const bool deck=i<m.Deck.size();
        cut.Points.push_back({p,deck ? m.Samples[m.Deck[i].Row].S : 0.,deck ? m.Deck[i].Offset : 0.});
    }
    for (auto p:m.Vertices)
        if (p.X==x0 || p.X==x1 || p.Y==y0 || p.Y==y1) shared.Vertices.push_back(p);
    for (Id side:{0u,1u})
        for (Id i=0;i<m.Samples.size();++i)
            shared.RoadsideZ[side].push_back(m.Vertices[m.Deck.size()+side*m.Samples.size()+i].Z);
    Writer route("QT.route","QTROUT02");
    route.Array(m.Offsets); route.Array(m.Samples); route.Array(shared.Vertices);
    route.Array(shared.RoadsideZ[0]); route.Array(shared.RoadsideZ[1]); route.Array(mask);
    route.Out.close();

    std::map<std::pair<Id,Id>,int> edges;
    double worst=0.,smallest=1e9,minNormal=1.;
    Id splits=0;
    for (Id index=0;index<m.Faces.size();++index)
    {
        const Face face=m.Faces[index];
        const bool road=face.Kind==1 || face.Kind==2;
        const Id band=road ? std::min(m.Deck[face.A].Band,m.Deck[face.B].Band) : 0;
        const auto a=m.Vertices[face.A], b=m.Vertices[face.B], c=m.Vertices[face.C];
        const auto n=Cross(Delta(a,b),Delta(a,c));
        const auto unit=Unit(n);
        double area=0.;
        const Id owner=Owner(a.X,a.Y);
        const bool split=owner!=Owner(b.X,b.Y) || owner!=Owner(c.X,c.Y);
        splits+=split;
        for (Id k=0;k<4;++k)
        {
            if (!split && owner!=k) continue;
            Polygon part{face.A,face.B,face.C};
            if (split) part=cut.Half(cut.Half(part,0,(k&1)!=0),1,(k&2)!=0);
            auto& cell=cells[k]; auto& t=cell.Tile;
            for (std::size_t j=2;j<part.size();++j)
            {
                const Id p=part[0],q=part[j-1],r=part[j];
                const auto u=cut.Points[p].P,v=cut.Points[q].P,w=cut.Points[r].P;
                const auto normal=Cross(Delta(u,v),Delta(u,w));
                Require(normal.Z>0,"winding");
                const auto nu=Unit(normal);
                minNormal=std::min(minNormal,unit.X*nu.X+unit.Y*nu.Y+unit.Z*nu.Z);
                smallest=std::min(smallest,.5*normal.Z);
                area+=normal.Z;
                if (split) t.SplitFrames.push_back({t.Faces.size(),a,unit,Unit(Delta(a,b))});
                t.Faces.push_back({cell.Add(p,cut),cell.Add(q,cut),cell.Add(r,cut),face.Kind});
                t.Parents.push_back(index); t.Bands.push_back(band);
                for (auto [l,h]:{std::pair{p,q},std::pair{q,r},std::pair{r,p}})
                {
                    int& count=edges[std::minmax(l,h)];
                    const int sign=l<h ? 1 : -1;
                    Require(count==0 || count==-sign,"overlapping edge");
                    count=count ? 2 : sign;
                }
            }
        }
        worst=std::max(worst,std::abs(area-n.Z)*.5);
        Require(std::abs(area-n.Z)<1e-8,"source area loss");
    }
    Id outer=0;
    for (auto& [key,n]:edges) if (n!=2)
    {
        auto a=cut.Points[key.first].P,b=cut.Points[key.second].P;
        Require((a.X==b.X && (a.X==x0 || a.X==x1)) || (a.Y==b.Y && (a.Y==y0 || a.Y==y1)),"open internal edge");
        ++outer;
    }
    Require(minNormal>1.-1e-9,"child shading mismatch");
    std::cout<<std::setprecision(15)<<"QT topology edges="<<edges.size()<<" outer="<<outer
        <<" splits="<<splits<<" smallestM2="<<smallest<<" areaErrorM2="<<worst<<" normalDot="<<minNormal<<"\n";
    for (Id k=0;k<4;++k) cells[k].Write(k);
}
void Run()
{
    Mesh original,candidate;
    std::vector<double> mask,restored;
    auto data=Read("../input.road");
    Require(data.size()==14574380 && Replay::Decode(data.data(),data.size(),original,mask),"M1 replay");
    Build(original,mask);
    data=Read("QT.route");
    Require(Resident::Route({data.data(),data.size()},candidate,restored) && mask==restored,"route decode");
    candidate.Tiles.resize(4);
    for (Id k=0;k<4;++k)
    {
        data=Read(std::string(Names[k])+".cell");
        auto& tile=candidate.Tiles[k];
        Require(Resident::Piece({data.data(),data.size()},tile,k),"tile decode");
        for (Id i=0;i<tile.Faces.size();++i)
        {
            const auto f=original.Faces[tile.Parents[i]];
            Require(f.Kind==tile.Faces[i].Kind,"material");
            if (f.Kind==1 || f.Kind==2)
                Require(tile.Bands[i]==std::min(original.Deck[f.A].Band,original.Deck[f.B].Band),"paint");
        }
    }
    Require(Audit(original,candidate),"surface audit");
}
}
int main()
{
    try { QT::Run(); return 0; }
    catch (const std::exception& e) {std::cerr<<"QT generation failed: "<<e.what()<<"\n"; return 1;}
}
