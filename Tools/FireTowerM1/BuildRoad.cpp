// Standalone Win64 tool. Inputs are pinned by the caller before import.
#include "FireTowerReplay.h"
#include <cstdio>
#include <fstream>
#include <iostream>
#include <stdexcept>

using namespace FireTowerData;

static Mesh Import(const wchar_t* path)
{
    std::ifstream stream(path,std::ios::binary);
    Replay::Bytes data(8959336);
    Mesh m;
    if (!stream.read(reinterpret_cast<char*>(data.data()),data.size()) || stream.peek()!=EOF ||
        !m.Load(data.data(),data.size()) || m.Samples.size()!=5063 || m.Offsets.size()!=11 ||
        m.Faces.size()!=311040 || m.Vertices.size()!=155815)
        throw std::runtime_error("QT requires the locked Fire Tower FTMESH01 survey and terrain");
    return m;
}

int wmain(int argc,wchar_t** argv) try
{
    if (argc!=4) throw std::runtime_error("BuildRoad <original.ftm> <blended.ftm> <new-output>");
    const auto original=Import(argv[1]);
    auto road=Import(argv[2]);
    if (std::memcmp(original.Samples.data(),road.Samples.data(),road.Samples.size()*sizeof(Sample)))
        throw std::runtime_error("QT surveys disagree");
    // The accepted blended landscape uses the original grass slope mask.
    // Bake it so the editor needs neither source file for this launch.
    std::vector<double> mask;
    for (const auto& f : original.Faces)
    {
        const auto& a=original.Vertices[f.A];
        const auto& b=original.Vertices[f.B];
        const auto& c=original.Vertices[f.C];
        const double x=(b.Y-a.Y)*(c.Z-a.Z)-(b.Z-a.Z)*(c.Y-a.Y);
        const double y=(b.Z-a.Z)*(c.X-a.X)-(b.X-a.X)*(c.Z-a.Z);
        const double z=(b.X-a.X)*(c.Y-a.Y)-(b.Y-a.Y)*(c.X-a.X);
        mask.push_back(f.Kind==0 ? z/std::sqrt(x*x+y*y+z*z) : 0.);
    }
    if (!road.RefinePavement()) throw std::runtime_error("Unsupported QT cross section or banking");
    const auto bytes=Replay::Encode(road,mask.data(),std::uint32_t(mask.size()));
    Mesh decoded;
    std::vector<double> restored;
    if (!Replay::Decode(bytes.data(),bytes.size(),decoded,restored) ||
        bytes!=Replay::Encode(decoded,restored.data(),std::uint32_t(restored.size())))
        throw std::runtime_error("QT round trip failed");
    FILE* out=nullptr;
    if (_wfopen_s(&out,argv[3],L"wbx"))
        throw std::runtime_error("Cannot create QT output. Use an empty work directory.");
    const auto written=std::fwrite(bytes.data(),1,bytes.size(),out);
    if (std::fclose(out)!=0 || written!=bytes.size()) throw std::runtime_error("Incomplete QT file");
    return 0;
}
catch (const std::exception& e)
{
    std::cerr<<e.what()<<'\n';
    return 1;
}
