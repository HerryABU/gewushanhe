// Copyright HerryABU. All Rights Reserved.
// SPDX-License-Identifier: AGPL-3.0-or-later
#include "terrain.h"
#include <sstream>

namespace
{
    constexpr double Deg = 3.14159265358979323846 / 180.0;
}

double Terrain::RadiusAtLatitudeM(double LatDeg)
{
    // WGS84 椭圆上一点的法截面曲率半径（米）。
    const double B = LatDeg * Deg;
    const double Sin = std::sin(B);
    const double W = std::sqrt(1.0 - EarthEccentricitySq * Sin * Sin);
    return EarthEquatorialRadiusM / W;
}

double Terrain::HorizonDistanceM(double ObserverAltM, double LatDeg)
{
    if (ObserverAltM <= 0.0) return 0.0;
    const double R = RadiusAtLatitudeM(LatDeg);
    return std::sqrt(2.0 * R * ObserverAltM + ObserverAltM * ObserverAltM);
}

double Terrain::CurvatureDropM(double DistanceM, double LatDeg)
{
    if (DistanceM <= 0.0) return 0.0;
    const double R = RadiusAtLatitudeM(LatDeg);
    return DistanceM * DistanceM / (2.0 * R);
}

Vec3 Terrain::GeodeticToEcef(double LatDeg, double LonDeg, double AltM)
{
    const double B = LatDeg * Deg, L = LonDeg * Deg;
    const double SinB = std::sin(B), CosB = std::cos(B);
    const double SinL = std::sin(L), CosL = std::cos(L);
    const double W = std::sqrt(1.0 - EarthEccentricitySq * SinB * SinB);
    const double N = EarthEquatorialRadiusM / W;
    const double M = EarthEquatorialRadiusM * (1.0 - EarthEccentricitySq) / (W * W * W);
    // 右手系 ECEF：X=赤道本初子午线，Y=东经90°，Z=北极。
    const double X = (N + AltM) * CosB * CosL;
    const double Y = (N + AltM) * CosB * SinL;
    const double Z = (M * (1.0 - EarthEccentricitySq) + AltM) * SinB;
    return Vec3(X, Y, Z);
}

Vec3 Terrain::ToLocalEnu(double LatDeg, double LonDeg, double AltM,
                         double OriginLatDeg, double OriginLonDeg, double OriginAltM)
{
    // ECEF 差 -> 局部 ENU（东/北/天）。小范围近似用原点处旋转矩阵。
    const Vec3 P = GeodeticToEcef(LatDeg, LonDeg, AltM);
    const Vec3 O = GeodeticToEcef(OriginLatDeg, OriginLonDeg, OriginAltM);
    const double dx = P.X - O.X, dy = P.Y - O.Y, dz = P.Z - O.Z;
    const double B = OriginLatDeg * Deg, L = OriginLonDeg * Deg;
    const double SinB = std::sin(B), CosB = std::cos(B);
    const double SinL = std::sin(L), CosL = std::cos(L);
    const double East  = -SinL * dx + CosL * dy;
    const double North = -SinB * CosL * dx - SinB * SinL * dy + CosB * dz;
    const double Up    =  CosB * CosL * dx + CosB * SinL * dy + SinB * dz;
    return Vec3(East, North, Up);
}

bool Terrain::SampleElevation(const FDemGrid& Grid, double LonDeg, double LatDeg, double& OutAltM)
{
    if (Grid.CellDeg <= 0.0 || Grid.Width <= 0 || Grid.Height <= 0) return false;
    const double Gx = (LonDeg - Grid.MinLonDeg) / Grid.CellDeg;
    const double Gy = (LatDeg - Grid.MinLatDeg) / Grid.CellDeg;
    if (Gx < 0.0 || Gy < 0.0 || Gx > Grid.Width - 1 || Gy > Grid.Height - 1) return false;
    const int32_t X0 = static_cast<int32_t>(Gx), Y0 = static_cast<int32_t>(Gy);
    const int32_t X1 = mathx::Clamp(X0 + 1, 0, Grid.Width - 1);
    const int32_t Y1 = mathx::Clamp(Y0 + 1, 0, Grid.Height - 1);
    const double Fx = Gx - X0, Fy = Gy - Y0;
    const auto E = [&](int32_t X, int32_t Y) -> double {
        const size_t I = static_cast<size_t>(Y) * Grid.Width + X;
        return I < Grid.Elevations.size() ? Grid.Elevations[I] : 0.0;
    };
    const double Top = E(X0, Y0) * (1.0 - Fx) + E(X1, Y0) * Fx;
    const double Bot = E(X0, Y1) * (1.0 - Fx) + E(X1, Y1) * Fx;
    OutAltM = Top * (1.0 - Fy) + Bot * Fy;
    return true;
}

double Terrain::SlopeDegrees(const FDemGrid& Grid, int32_t X, int32_t Y)
{
    if (X < 1 || Y < 1 || X >= Grid.Width - 1 || Y >= Grid.Height - 1) return 0.0;
    const auto E = [&](int32_t I, int32_t J) -> double {
        const size_t K = static_cast<size_t>(J) * Grid.Width + I;
        return K < Grid.Elevations.size() ? Grid.Elevations[K] : 0.0;
    };
    const double Dx = (E(X + 1, Y) - E(X - 1, Y)) / (2.0 * Grid.CellDeg * 111320.0 * std::cos(Y * Grid.CellDeg * Deg));
    const double Dy = (E(X, Y + 1) - E(X, Y - 1)) / (2.0 * Grid.CellDeg * 110540.0);
    return std::atan(std::sqrt(Dx * Dx + Dy * Dy)) / Deg;
}

double Terrain::LocalReliefM(const FDemGrid& Grid, int32_t Cx, int32_t Cy, int32_t RadiusCells)
{
    double Min = 1e30, Max = -1e30;
    for (int32_t Y = std::max(0, Cy - RadiusCells); Y <= std::min(Grid.Height - 1, Cy + RadiusCells); ++Y)
    {
        for (int32_t X = std::max(0, Cx - RadiusCells); X <= std::min(Grid.Width - 1, Cx + RadiusCells); ++X)
        {
            const size_t K = static_cast<size_t>(Y) * Grid.Width + X;
            if (K >= Grid.Elevations.size()) continue;
            const double V = Grid.Elevations[K];
            Min = std::min(Min, V); Max = std::max(Max, V);
        }
    }
    return Max > Min ? Max - Min : 0.0;
}

bool Terrain::ParseDemCsv(const std::string& CsvText, FDemGrid& OutGrid, std::string& OutError)
{
    // 格式：前4行 #min_lon=.. #min_lat=.. #cell_deg=.. #width=..,height=..
    // 之后每行为高程（空格或逗号分隔，行长 width）。
    std::istringstream In(CsvText);
    std::string Line;
    while (std::getline(In, Line))
    {
        if (Line.empty()) continue;
        if (Line[0] == '#')
        {
            if (Line.find("min_lon=") != std::string::npos) OutGrid.MinLonDeg = std::stod(Line.substr(Line.find('=') + 1));
            else if (Line.find("min_lat=") != std::string::npos) OutGrid.MinLatDeg = std::stod(Line.substr(Line.find('=') + 1));
            else if (Line.find("cell_deg=") != std::string::npos) OutGrid.CellDeg = std::stod(Line.substr(Line.find('=') + 1));
            else if (Line.find("size=") != std::string::npos)
            {
                const size_t Comma = Line.find(',');
                if (Comma != std::string::npos)
                {
                    OutGrid.Width = std::stoi(Line.substr(Line.find('=') + 1, Comma - Line.find('=') - 1));
                    OutGrid.Height = std::stoi(Line.substr(Comma + 1));
                }
            }
            continue;
        }
        std::istringstream Row(Line);
        std::string Tok;
        while (std::getline(Row, Tok, ',')) { if (!Tok.empty()) OutGrid.Elevations.push_back(static_cast<float>(std::stod(Tok))); }
    }
    if (OutGrid.Width <= 0 || OutGrid.Height <= 0 || OutGrid.Elevations.size() < static_cast<size_t>(OutGrid.Width * OutGrid.Height))
    {
        OutError = "invalid DEM grid";
        return false;
    }
    OutError.clear();
    return true;
}
