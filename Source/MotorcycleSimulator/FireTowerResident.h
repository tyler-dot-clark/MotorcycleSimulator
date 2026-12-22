#pragma once
#include "FireTowerMesh.h"
#include <type_traits>

namespace FireTowerData
{
// Canonical Win64 little-endian arrays. Verify the pinned manifest and payload
// digests first. No source triangles, acceleration structures or UE objects.
struct Resident
{
    using Bytes=std::vector<std::uint8_t>;
    static_assert(sizeof(Mesh::Basis)==80 && sizeof(Mesh::Address)==16);
    struct Reader
    {
        const std::uint8_t* P;
        std::size_t Remaining;
        bool Header(const char* magic)
        {
            if (Remaining<8 || std::memcmp(P,magic,8)) return false;
            P+=8; Remaining-=8; return true;
        }
        template<class T> bool Array(std::vector<T>& values)
        {
            static_assert(std::is_trivially_copyable_v<T>);
            if (Remaining<4) return false;
            std::uint32_t count;
            std::memcpy(&count,P,4);
            const auto bytes=sizeof(T)*count;
            if (bytes>Remaining-4 || count>1000000) return false;
            values.resize(count);
            if (bytes) std::memcpy(values.data(),P+4,bytes);
            P+=4+bytes; Remaining-=4+bytes;
            return true;
        }
    };
    static bool Route(Reader r,Mesh& m,std::vector<double>& planting)
    {
        return r.Header("QTROUT02") && r.Array(m.Offsets) && r.Array(m.Samples) &&
            r.Array(m.Vertices) && r.Array(m.RoadsideZ[0]) && r.Array(m.RoadsideZ[1]) &&
            r.Array(planting) && !r.Remaining && m.Samples.size()==5063 &&
            m.Offsets.size()==11 && m.Vertices.size()==588 && planting.size()==311040 &&
            m.RoadsideZ[0].size()==m.Samples.size() && m.RoadsideZ[1].size()==m.Samples.size();
    }
    static bool Piece(Reader r,Mesh& t,unsigned id,bool joined=false)
    {
        if (!r.Header(joined ? "QTCELL05":"QTCELL02") || !r.Array(t.Vertices) || !r.Array(t.Faces) ||
            !r.Array(t.Stations) || !r.Array(t.Deck) || !r.Array(t.Parents) ||
            !r.Array(t.Bands) || !r.Array(t.SplitFrames) ||
            (joined && (!r.Array(t.Tags) || t.Tags.size()!=t.Faces.size())) || r.Remaining) return false;
        const auto n=t.Vertices.size();
        if (!n || t.Faces.empty() || t.Stations.size()!=n || t.Deck.size()!=n ||
            t.Faces.size()!=t.Parents.size() || t.Bands.size()!=t.Faces.size()) return false;
        for (const auto& p : t.Vertices)
            if (!Mesh::InRange(p.X) || !Mesh::InRange(p.Y) || !Mesh::InRange(p.Z) ||
                ((id&1) ? p.X<CutX : p.X>CutX) || ((id&2) ? p.Y<CutY : p.Y>CutY)) return false;
        for (std::size_t i=0;i<t.Faces.size();++i)
        {
            const auto& f=t.Faces[i];
            if (f.A>=n || f.B>=n || f.C>=n || f.Kind>3 || t.Bands[i]>=10 ||
                (!joined && t.Parents[i]>=((f.Kind==1 || f.Kind==2) ? 372578u : 311040u))) return false;
            if (joined)
            {
                const auto a=t.Tags[i];
                Hit test;
                test.Kind=f.Kind; test.Road=a.Road; test.Role=a.Role; test.Recovery=a.Recovery;
                if (a.Road>WO || a.Role>Bank || a.Reserved || (a.Recovery && !Eligible(test)) ||
                    ((f.Kind==1 || f.Kind==2) && !a.Road)) return false;
            }
            const auto& a=t.Vertices[f.A]; const auto& b=t.Vertices[f.B]; const auto& c=t.Vertices[f.C];
            if (!((b.X-a.X)*(c.Y-a.Y)>(b.Y-a.Y)*(c.X-a.X))) return false;
        }
        return t.Build();
    }
};
}
