#pragma once
// FTMESH01: read once, then share as const. All coordinates and distances are
// metres in the supplied scene frame (X east, Y south, Z up). No UE headers.
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <limits>
#include <utility>
#include <vector>

namespace FireTowerData
{
struct Sample { double S, X, Y, Z, TX, TY; };
struct Vertex { double X, Y, Z; };
struct Face { std::uint32_t A, B, C, Kind; };
struct Hit
{
    double Z = 0., NX = 0., NY = 0., NZ = 1.;
    double S = 0., Offset = 0.;  // Valid for asphalt (1) and shoulder (2) only.
    std::uint32_t Kind = 0, FaceIndex = 0;
};

class Mesh
{
    using Index = std::uint32_t;
    static constexpr double Cell = 6.;
    static constexpr double Pad = 1.e-7;
    double X0 = 0., Y0 = 0., X1 = 0., Y1 = 0.;
    Index Columns = 0, Rows = 0;
    // Face IDs for grid cell k are in [Starts[k], Starts[k+1]).
    std::vector<Index> Starts;
    std::vector<Index> Ids;

    static Index Read32(const std::uint8_t*& ptr)
    {
        const Index v = Index(ptr[0]) | (Index(ptr[1]) << 8) |
                        (Index(ptr[2]) << 16) | (Index(ptr[3]) << 24);
        ptr += 4;
        return v;
    }

    static double Read64(const std::uint8_t*& ptr)
    {
        static_assert(sizeof(double) == 8 && std::numeric_limits<double>::is_iec559,
                      "FTMESH01 requires IEEE binary64");
        const std::uint64_t bitsLo = Read32(ptr);
        const std::uint64_t bits = bitsLo | (std::uint64_t(Read32(ptr)) << 32);
        double value;
        std::memcpy(&value, &bits, sizeof(value));
        return value;
    }

    static bool InRange(double value)
    {
        return std::isfinite(value) && std::abs(value) < 1.e6;
    }

    static Index Coord(double value, double origin, Index count)
    {
        const double d = (value - origin) / Cell;
        if (d <= 0.) return 0;
        return d >= count ? count - 1 : static_cast<Index>(d);
    }

    struct Box { Index L, R, T, B; };
    Box Coverage(const Face& f) const
    {
        const Vertex& a = Vertices[f.A];
        const Vertex& b = Vertices[f.B];
        const Vertex& c = Vertices[f.C];
        return {Coord((std::min)({a.X,b.X,c.X}) - Pad, X0, Columns),
                Coord((std::max)({a.X,b.X,c.X}) + Pad, X0, Columns),
                Coord((std::min)({a.Y,b.Y,c.Y}) - Pad, Y0, Rows),
                Coord((std::max)({a.Y,b.Y,c.Y}) + Pad, Y0, Rows)};
    }

    bool Build()
    {
        X0 = X1 = Vertices.front().X;
        Y0 = Y1 = Vertices.front().Y;
        for (const Vertex& v : Vertices)
        {
            X0 = (std::min)(X0, v.X); X1 = (std::max)(X1, v.X);
            Y0 = (std::min)(Y0, v.Y); Y1 = (std::max)(Y1, v.Y);
        }
        Columns = static_cast<Index>((X1 - X0) / Cell) + 1;
        Rows = static_cast<Index>((Y1 - Y0) / Cell) + 1;
        if (std::uint64_t(Columns) * Rows > 4000000u) return false;
        Starts.assign(Columns * Rows + 1, 0);
        Index total = 0;
        for (const Face& f : Faces)
        {
            const Box q = Coverage(f);
            const Index count = (q.R - q.L + 1) * (q.B - q.T + 1);
            if (count > 65536u || count > 32000000u - total) return false;
            total += count;
            for (Index j = q.T; j <= q.B; ++j)
                for (Index i = q.L; i <= q.R; ++i)
                    ++Starts[j * Columns + i + 1];
        }
        for (std::size_t k = 1; k < Starts.size(); ++k) Starts[k] += Starts[k-1];
        auto cursor = Starts;
        Ids.resize(total);
        for (Index k = 0; k < Faces.size(); ++k)
        {
            const Box q = Coverage(Faces[k]);
            for (Index j = q.T; j <= q.B; ++j)
                for (Index i = q.L; i <= q.R; ++i)
                    Ids[cursor[j * Columns + i]++] = k;
        }
        return true;
    }

    bool Parse(const std::uint8_t* ptr, std::size_t bytes)
    {
        if (!ptr || bytes < 24 || std::memcmp(ptr, "FTMESH01", 8) != 0) return false;
        ptr += 8;
        const Index ns = Read32(ptr), nv = Read32(ptr), nf = Read32(ptr), no = Read32(ptr);
        if (ns < 2 || ns > 100000 || no < 2 || no > 64 || nv > 2500000 ||
            nf == 0 || nf > 5000000 || nv < ns * no) return false;
        if (bytes != 24ull + 8ull * no + 48ull * ns + 24ull * nv + 16ull * nf) return false;
        Offsets.reserve(no);
        for (Index i = 0; i < no; ++i)
        {
            const double d = Read64(ptr);
            if (!InRange(d) || (i && d <= Offsets.back())) return false;
            Offsets.push_back(d);
        }
        Samples.reserve(ns);
        for (Index i = 0; i < ns; ++i)
        {
            const Sample p{Read64(ptr), Read64(ptr), Read64(ptr), Read64(ptr), Read64(ptr), Read64(ptr)};
            const double norm2 = p.TX*p.TX + p.TY*p.TY;
            if (!InRange(p.S) || !InRange(p.X) || !InRange(p.Y) || !InRange(p.Z) ||
                !std::isfinite(norm2) || std::abs(norm2-1.) > 1.e-4 ||
                (i ? (p.S <= Samples.back().S || p.TX*Samples.back().TX + p.TY*Samples.back().TY <= 0.)
                   : std::abs(p.S) > 1.e-6)) return false;
            Samples.push_back(p);
        }
        Vertices.reserve(nv);
        for (Index i = 0; i < nv; ++i)
        {
            const Vertex p{Read64(ptr), Read64(ptr), Read64(ptr)};
            if (!InRange(p.X) || !InRange(p.Y) || !InRange(p.Z)) return false;
            Vertices.push_back(p);
        }
        Faces.reserve(nf);
        for (Index i = 0; i < nf; ++i)
        {
            const Face f{Read32(ptr), Read32(ptr), Read32(ptr), Read32(ptr)};
            if (f.Kind > 3 || f.A >= nv || f.B >= nv || f.C >= nv) return false;
            if ((f.Kind == 1 || f.Kind == 2) &&
                (f.A >= ns*no || f.B >= ns*no || f.C >= ns*no)) return false;
            const Vertex& a = Vertices[f.A];
            const Vertex& b = Vertices[f.B];
            const Vertex& c = Vertices[f.C];
            if ((b.X-a.X)*(c.Y-a.Y) - (b.Y-a.Y)*(c.X-a.X) <= 1.e-12) return false;
            Faces.push_back(f);
        }
        return Build();
    }

public:
    std::vector<double> Offsets;
    std::vector<Sample> Samples;
    std::vector<Vertex> Vertices;
    std::vector<Face> Faces;

    // Failure preserves the previous mesh. Check the result before enabling a ride.
    bool Load(const std::uint8_t* data, std::size_t size)
    {
        Mesh candidate;
        if (!candidate.Parse(data, size)) return false;
        *this = std::move(candidate);
        return true;
    }

    Sample At(double s) const
    {
        if (Samples.empty()) return {};
        if (!(s > Samples.front().S)) return Samples.front();
        if (s >= Samples.back().S) return Samples.back();
        const auto it = std::upper_bound(Samples.begin(), Samples.end(), s,
            [](double d, const Sample& p){return d < p.S;});
        const Sample& a = *(it-1);
        const Sample& b = *it;
        const double t = (s-a.S)/(b.S-a.S);
        const double tx = a.TX + t*(b.TX-a.TX), ty = a.TY + t*(b.TY-a.TY);
        const double inv = 1./std::sqrt(tx*tx + ty*ty);
        return {s, a.X+t*(b.X-a.X), a.Y+t*(b.Y-a.Y), a.Z+t*(b.Z-a.Z), tx*inv, ty*inv};
    }

    // Uses the same triangles as rendering. Tie at a seam: asphalt, gravel, ground.
    // No height limit here. The contact model decides if the wheel can reach the hit.
    bool Query(double x, double y, Hit& out) const
    {
        out = Hit{};
        if (Starts.empty() || !(x >= X0-Pad && x <= X1+Pad && y >= Y0-Pad && y <= Y1+Pad)) return false;
        const Index k = Coord(y,Y0,Rows) * Columns + Coord(x,X0,Columns);
        unsigned best = 0;
        for (Index id = Starts[k]; id < Starts[k+1]; ++id)
        {
            const Face& f = Faces[Ids[id]];
            const unsigned rank = f.Kind == 1 ? 3u : f.Kind == 2 ? 2u : 1u;
            if (rank <= best) continue;
            const Vertex& a = Vertices[f.A];
            const Vertex& b = Vertices[f.B];
            const Vertex& c = Vertices[f.C];
            const double ux = b.X-a.X, uy = b.Y-a.Y, vx = c.X-a.X, vy = c.Y-a.Y;
            const double nz = ux*vy - uy*vx, dx = x-a.X, dy = y-a.Y;
            const double wb = dx*vy - dy*vx, wc = ux*dy - uy*dx, wa = nz-wb-wc;
            const double eps = -1.e-9*nz;
            if (wb < eps || wc < eps || wa < eps) continue;
            const double uz = b.Z-a.Z, vz = c.Z-a.Z;
            const double nx = uy*vz - uz*vy, ny = uz*vx - ux*vz;
            const double mag = std::sqrt(nx*nx + ny*ny + nz*nz);
            out.NX = nx/mag; out.NY = ny/mag; out.NZ = nz/mag;
            out.Z = a.Z + (wb*uz + wc*vz)/nz;
            out.Kind = f.Kind; out.FaceIndex = Ids[id];
            best = rank;
            if (rank > 1)
            {
                const Index n = static_cast<Index>(Offsets.size());
                out.S = (wa*Samples[f.A/n].S + wb*Samples[f.B/n].S + wc*Samples[f.C/n].S)/nz;
                out.Offset = (wa*Offsets[f.A%n] + wb*Offsets[f.B%n] + wc*Offsets[f.C%n])/nz;
                if (rank == 3) return true;
            }
        }
        return best != 0;
    }
};
} // namespace FireTowerData
