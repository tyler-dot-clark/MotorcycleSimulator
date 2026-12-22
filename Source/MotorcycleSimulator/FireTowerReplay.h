#pragma once
#include "FireTowerMesh.h"
#include <type_traits>

// Development interchange for a single *finished* QT surface. The Win64
// producer and consumer share this layout. No pointers, caches or UE types.
// Do not accept arbitrary files. Verify the pinned build digest before Decode.
namespace FireTowerData
{
struct Replay
{
    using Bytes = std::vector<std::uint8_t>;
    static_assert(sizeof(Sample)==48 && sizeof(Vertex)==24 && sizeof(Face)==16 &&
                  sizeof(Mesh::Address)==16 && sizeof(double)==8);
    static constexpr char Magic[]="QTROAD01";

    static Bytes Encode(const Mesh& m, const double* planting, std::uint32_t count)
    {
        Bytes out(Magic,Magic+8);
        auto append=[&](const auto* data,std::uint32_t size)
        {
            using T=std::remove_reference_t<decltype(*data)>;
            static_assert(std::is_trivially_copyable_v<T>);
            const auto* n=reinterpret_cast<const std::uint8_t*>(&size);
            const auto* p=reinterpret_cast<const std::uint8_t*>(data);
            out.insert(out.end(),n,n+4);
            out.insert(out.end(),p,p+sizeof(T)*size);
        };
        auto section=[&](const auto& v){ append(v.data(),std::uint32_t(v.size())); };
        section(m.Offsets); section(m.Samples); section(m.Vertices); section(m.Faces);
        section(m.Deck); section(m.RowStarts); append(planting,count);
        return out;
    }

    static bool Decode(const std::uint8_t* data,std::size_t size,Mesh& result,std::vector<double>& planting)
    {
        if (!data || size<8 || std::memcmp(data,Magic,8)) return false;
        const auto* p=data+8;
        const auto* end=data+size;
        auto section=[&](auto& v,std::size_t expected)
        {
            if (end-p<4 || Mesh::Read32(p)!=expected) return false;
            const auto bytes=expected*sizeof(v[0]);
            if (bytes>std::size_t(end-p)) return false;
            v.resize(expected);
            std::memcpy(v.data(),p,bytes);
            p+=bytes;
            return true;
        };
        Mesh m;
        std::vector<double> mask;
        if (!section(m.Offsets,11) || !section(m.Samples,5063) || !section(m.Vertices,186584) ||
            !section(m.Faces,372578) || !section(m.Deck,86462) || !section(m.RowStarts,5064) ||
            !section(mask,311040) || p!=end || m.RowStarts.front()!=0 ||
            m.RowStarts.back()!=m.Deck.size()) return false;
        for (std::size_t i=0; i<m.Samples.size(); ++i)
        {
            if (m.RowStarts[i]>=m.RowStarts[i+1] || m.RowStarts[i+1]>m.Deck.size()) return false;
            for (auto k=m.RowStarts[i]; k<m.RowStarts[i+1]; ++k)
                if (m.Deck[k].Row!=i || m.Deck[k].Band>=m.Offsets.size()) return false;
        }
        for (std::size_t i=0; i<m.Faces.size(); ++i)
        {
            const auto& f=m.Faces[i];
            const bool road=f.Kind==1 || f.Kind==2;
            const auto limit=road ? m.Deck.size() : m.Vertices.size();
            if (f.Kind>3 || f.A>=limit || f.B>=limit || f.C>=limit || (!road && i>=mask.size())) return false;
        }
        if (!m.Build()) return false;
        result=std::move(m);
        planting=std::move(mask);
        return true;
    }
};
}
