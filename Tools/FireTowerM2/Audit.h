#pragma once
#include "FireTowerMesh.h"
#include <array>
#include <iomanip>
#include <iostream>
#include <string>

// Independent of the clipping implementation. The reference determines where
// to sample. In particular, At(s) plus a normal offset is generally NOT the
// intersection of a cut with a line of constant offset on the finished mesh.
namespace FireTowerData
{
namespace BoundaryAudit
{
constexpr double XCut = 1219.3751499728278, YCut = -100.18731929617513;
constexpr double Guide[][3] = {
    {142.638,143.372,144.117}, {395.986,397.631,399.301},
    {1554.323,1554.128,1553.932}, {2170.499,2169.993,2169.478},
    {2467.879,2467.456,2467.033}, {3170.629,3171.098,3171.566},
    {3681.799,3682.279,3682.771}, {4537.173,4535.773,4534.383},
    {4667.668,4669.235,4670.725}
};
struct Point { double S, X, Y; };
using Paths = std::array<std::vector<Point>,3>;

// Solve the two affine equations (plane, signed offset) on each triangle.
// Run once on M1 and independently on the decoded tile faces. Shared edges
// may report the same root multiple times, including from opposite tiles.
inline Paths Intersections(const Mesh& data)
{
    Paths paths;
    auto scan = [&](const Mesh& m, bool cut)
    {
        const auto station = [&](unsigned i)
        {
            return cut ? m.Stations[i] : m.Samples[m.Deck[i].Row].S;
        };
        for (const Face& f : m.Faces)
        {
            if (f.Kind != 1) continue;
            const auto &a=m.Vertices[f.A], &b=m.Vertices[f.B], &c=m.Vertices[f.C];
            for (bool east : {false,true})
            {
                const auto distance=[&](Vertex p){ return east ? p.X-XCut : p.Y-YCut; };
                const double p=distance(a), q=distance(b), r=distance(c);
                if (std::min({p,q,r})>0. || std::max({p,q,r})<0.) continue;
                const double l=m.Deck[f.A].Offset;
                const double u=m.Deck[f.B].Offset-l, v=m.Deck[f.C].Offset-l;
                const double det=(q-p)*v-(r-p)*u;
                if (det==0.) continue;
                for (int k=0; k<3; ++k)
                {
                    const double offset=(k-1)*1.75-l;
                    const double wb=(-p*v-(r-p)*offset)/det;
                    const double wc=((q-p)*offset+p*u)/det;
                    if (std::min({1.-wb-wc,wb,wc}) < -1.e-9) continue;
                    const auto mix=[&](double x,double y,double z){ return x+wb*(y-x)+wc*(z-x); };
                    paths[k].push_back({mix(station(f.A),station(f.B),station(f.C)),
                        east ? XCut : mix(a.X,b.X,c.X), east ? mix(a.Y,b.Y,c.Y) : YCut});
                }
            }
        }
    };
    if (data.Tiles.empty()) scan(data,false);
    else for (const auto& t : data.Tiles) scan(t,true);
    for (auto& path : paths)
    {
        std::sort(path.begin(),path.end(),[](Point a,Point b){ return a.S<b.S; });
        path.erase(std::unique(path.begin(),path.end(),[](Point a,Point b)
        {
            return std::abs(a.S-b.S)<1.e-8 && std::hypot(a.X-b.X,a.Y-b.Y)<1.e-8;
        }),path.end());
    }
    return paths;
}

struct Stats
{
    int Count=0;
    double Height=-1., X=0., Y=0., Pitch=0., Step=0.;
    void Add(double error, double x, double y)
    {
        ++Count;
        if (error>Height) { Height=error; X=x; Y=y; }
    }
    void Print() const
    {
        std::cout<<" probes="<<Count<<" maxMm="<<1000.*Height<<" x="<<X<<" y="<<Y
                 <<" pitchDeg="<<Pitch<<" stepDeg="<<Step<<'\n';
    }
};
}

inline bool Audit(const Mesh& source,const Mesh& candidate)
{
    using namespace BoundaryAudit;
    auto fail=[](const char* what, double x, double y)
    {
        std::cerr<<std::setprecision(16)<<"QT audit failed: "<<what<<" at "<<x<<", "<<y<<'\n';
        return false;
    };
    if (CutX!=XCut || CutY!=YCut || !source.Tiles.empty() || candidate.Tiles.size()!=4 || source.Samples.size()!=5063 ||
        candidate.Samples.size()!=source.Samples.size() ||
        std::memcmp(source.Samples.data(),candidate.Samples.data(),source.Samples.size()*sizeof(Sample)))
        return fail("survey or tile count",0,0);
    const auto control=Intersections(source), pieces=Intersections(candidate);
    for (int k=0;k<3;++k)
        if (control[k].size()!=9 || pieces[k].size()!=9)
            return fail("missing or extra crossings",double(control[k].size()),double(pieces[k].size()));

    Stats all;
    auto probe=[&](Stats& stats,double x,double y,double* heights=nullptr)
    {
        Hit a,b;
        if (!source.Query(x,y,a) || !candidate.Query(x,y,b)) return fail("support gap",x,y);
        if (a.Kind!=b.Kind) return fail("material",x,y);
        const double dz=std::abs(a.Z-b.Z);
        if (!(dz<=.001 && std::abs(a.S-b.S)<=.001 && std::abs(a.Offset-b.Offset)<=.001))
            return fail("height or deck address",x,y);
        if (heights) { heights[0]=a.Z; heights[1]=b.Z; }
        stats.Add(dz,x,y);
        all.Add(dz,x,y);
        return true;
    };

    const auto precision=std::cout.precision(14);
    for (int i=0;i<9;++i)
    {
        Stats stats;
        const bool east=i==6;
        for (int k=0;k<3;++k)
        {
            const auto a=control[k][i], b=pieces[k][i];
            // The table is rounded and approximate. Only the resolved M1
            // intersections, never the guide, are used for the tolerance.
            if (std::abs(a.S-Guide[i][k])>.005 || std::abs(a.S-Crossings[i][k])>1.e-7 ||
                std::abs(b.S-a.S)>.001 ||
                std::hypot(a.X-b.X,a.Y-b.Y)>.001 || (east ? a.X!=XCut : a.Y!=YCut))
                return fail("crossing location",a.X,a.Y);
            for (double d : {0.,1.e-6,-1.e-6,.0001,-.0001,.001,-.001,.01,-.01})
                if (!probe(stats,a.X+(east?d:0.),a.Y+(east?0.:d))) return false;

            // Signed 1.40 m wheel chord in both directions, 1 cm station
            // increments. Compare the pitch and the *additional* pitch step.
            for (int sign : {-1,1})
            {
                double last=0.;
                for (int n=-400;n<=400;++n)
                {
                    const Sample s=source.At(a.S+sign*n*.01);
                    const double x=s.X-(k-1)*1.75*s.TY, y=s.Y+(k-1)*1.75*s.TX;
                    double front[2],rear[2];
                    if (!probe(stats,x,y) ||
                        !probe(stats,x+sign*.7*s.TX,y+sign*.7*s.TY,front) ||
                        !probe(stats,x-sign*.7*s.TX,y-sign*.7*s.TY,rear)) return false;
                    const double diff=(std::atan2(front[1]-rear[1],1.4)-
                        std::atan2(front[0]-rear[0],1.4))*57.29577951308232;
                    stats.Pitch=std::max(stats.Pitch,std::abs(diff));
                    if (n>-400) stats.Step=std::max(stats.Step,std::abs(diff-last));
                    last=diff;
                    if (stats.Pitch>.003 || stats.Step>.003) return fail("wheel chord",x,y);
                }
            }
        }
        // Cross both shoulders and their grass margins, straight and
        // diagonally. Also follow the exact cut line across the road width.
        const auto center=control[1][i];
        for (int n=-500;n<=500;++n)
        {
            const double l=n*.01;
            for (double slope : {-.75,0.,.75})
            {
                const auto s=source.At(center.S+l*slope);
                if (!probe(stats,s.X-l*s.TY,s.Y+l*s.TX)) return false;
            }
            for (double d : {-.0001,0.,.0001})
                if (!probe(stats,center.X+(east?d:1.7*l),center.Y+(east?1.7*l:d))) return false;
        }
        all.Pitch=std::max(all.Pitch,stats.Pitch);
        all.Step=std::max(all.Step,stats.Step);
        std::cout<<"QT audit crossing="<<i+1<<" left="<<control[0][i].S
                 <<" center="<<center.S<<" right="<<control[2][i].S;
        stats.Print();
    }

    // Both tiles must meet exactly on the shared edge. Away from the plane
    // by 1 micron (ten times the spatial index pad) only the owner can hit.
    Stats seam;
    for (const Mesh& tile : candidate.Tiles)
    for (const auto& f : tile.Faces)
    {
        const unsigned ids[]={f.A,f.B,f.C,f.A};
        for (int k=0;k<3;++k)
        {
            const auto &a=tile.Vertices[ids[k]], &b=tile.Vertices[ids[k+1]];
            const bool east=a.X==XCut && b.X==XCut;
            if (!east && !(a.Y==YCut && b.Y==YCut)) continue;
            if (east ? a.Y>b.Y : a.X>b.X) continue; // only one of the two opposing edges
            for (double d : {-1.e-6,0.,1.e-6})
            {
                const double x=(a.X+b.X)*.5+(east?d:0.), y=(a.Y+b.Y)*.5+(east?0.:d);
                if (!probe(seam,x,y)) return false;
                Hit h;
                int hits=0;
                for (const auto& piece : candidate.Tiles)
                    if (piece.Query(x,y,h)) ++hits;
                if (hits!=(d==0. ? 2 : 1)) return fail("unmatched edge or overlap",x,y);
            }
        }
    }
    if (seam.Count==0) return fail("no shared edges",XCut,YCut);
    std::cout<<"QT audit crossing=seam";
    seam.Print();

    Stats corner;
    for (double dx : {-1.,-.01,-.001,-1.e-6,0.,1.e-6,.001,.01,1.})
    for (double dy : {-1.,-.01,-.001,-1.e-6,0.,1.e-6,.001,.01,1.})
    {
        const double x=XCut+dx,y=YCut+dy;
        if (!probe(corner,x,y)) return false;
        Hit h;
        int hits=0;
        for (const auto& piece : candidate.Tiles)
            if (piece.Query(x,y,h)) ++hits;
        if (hits!=(dx==0.?2:1)*(dy==0.?2:1)) return fail("corner overlap or gap",x,y);
    }
    std::cout<<"QT audit crossing=corner";
    corner.Print();

    Stats notch;
    for (int index : {1951,2639})
    {
        const auto& s=source.Samples[index];
        Hit h;
        if (!probe(notch,s.X,s.Y) || !candidate.Query(s.X,s.Y,h) || h.Kind!=1 ||
            std::abs(h.S-s.S)>.001 || std::abs(h.Z-s.Z)>.001) return fail("Notch",s.X,s.Y);
    }
    std::cout<<"QT audit crossing=notch";
    notch.Print();

    // Exercise each child centroid in the six-triangle fan around the
    // crossing 8 paint vertex. Check identity in the interior, away from
    // the ambiguity of queries lying exactly on a shared parent edge.
    Stats sliver;
    const auto& v=source.Vertices[73501];
    if (std::abs((YCut-v.Y)-.00078157538428)>1.e-10 || !probe(sliver,v.X,v.Y))
        return fail("paint vertex",v.X,v.Y);
    int children=0, retained=0;
    double minArea=1.;
    for (const Mesh& tile : candidate.Tiles)
    {
        for (const auto& p : tile.Vertices)
            if (p.X==v.X && p.Y==v.Y && p.Z==v.Z) ++retained;
        for (size_t i=0;i<tile.Faces.size();++i)
        {
            const auto parent=tile.Parents[i];
            if (parent>=source.Faces.size()) return fail("unknown parent",v.X,v.Y);
            const auto& original=source.Faces[parent];
            if (original.A!=73501 && original.B!=73501 && original.C!=73501) continue;
            const auto& f=tile.Faces[i];
            const auto &a=tile.Vertices[f.A], &b=tile.Vertices[f.B], &c=tile.Vertices[f.C];
            const double x=(a.X+b.X+c.X)/3., y=(a.Y+b.Y+c.Y)/3.;
            Hit h;
            if (!probe(sliver,x,y) || !candidate.Query(x,y,h) || h.FaceIndex!=parent)
                return fail("sliver parent",x,y);
            minArea=std::min(minArea,.5*((b.X-a.X)*(c.Y-a.Y)-(b.Y-a.Y)*(c.X-a.X)));
            ++children;
        }
    }
    if (retained!=1 || children!=14 || minArea<=0.) return fail("sliver fan",v.X,v.Y);
    std::cout<<"QT audit crossing=sliver gapMm="<<1000.*(YCut-v.Y)
             <<" children="<<children<<" minAreaM2="<<minArea;
    sliver.Print();
    std::cout<<"QT audit crossing=all";
    all.Print();
    std::cout.precision(precision);
    return true;
}
}
