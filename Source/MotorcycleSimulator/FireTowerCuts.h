#pragma once
namespace FireTowerData
{
    inline constexpr double CutX=1219.3751499728278, CutY=-100.18731929617513;
    inline constexpr unsigned Owner(double x, double y)
    {
        return (x>=CutX ? 1u : 0u) | (y>=CutY ? 2u : 0u);
    }
    inline constexpr const char* Names[]={"NW","NE","SW","SE"};
    // Measured on the finished QTROAD01 triangles. Audit regenerates these independently.
    inline constexpr double Crossings[9][3]={
        {142.6386814,143.3720931,144.1179625}, {395.9861323,397.6309651,399.3007932},
        {1554.3228469,1554.1280698,1553.9316097}, {2170.501377,2169.9930417,2169.4794453},
        {2467.8787942,2467.4557514,2467.0327086}, {3170.6291949,3171.0975181,3171.5659191},
        {3681.799327,3682.2793756,3682.771009}, {4537.1720072,4535.7728265,4534.3826417},
        {4667.6681948,4669.2348568,4670.7237194}
    };
}
