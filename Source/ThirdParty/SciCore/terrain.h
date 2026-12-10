// Copyright HerryABU. All Rights Reserved.
// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once
#include "core_types.h"

/**
 * 地形与地球曲率纯核心（需求 8.A.4，零 UE 依赖）。
 * 椭球 WGS84：地平线距离、地球曲率下沉量、DEM 采样/坡度/起伏、
 * 大地坐标(Lat/Lon/Alt) <-> 局部 ENU 切平面（原点重定位）。
 * 坐标右手系：X=East, Y=North, Z=Up（局部 ENU）。
 */
namespace Terrain
{
    constexpr double EarthEquatorialRadiusM = 6378137.0;      // WGS84 a
    constexpr double EarthFlattening = 1.0 / 298.257223563;    // WGS84 f
    constexpr double EarthPolarRadiusM = EarthEquatorialRadiusM * (1.0 - EarthFlattening);
    constexpr double EarthEccentricitySq = EarthFlattening * (2.0 - EarthFlattening);

    /** 某纬度处的地球半径（米，WGS84 椭球法截面）。 */
    double RadiusAtLatitudeM(double LatDeg);

    /** 地平线距离（米）：d ≈ sqrt(2Rh+h²)，R 为该纬度半径。 */
    double HorizonDistanceM(double ObserverAltM, double LatDeg);

    /** 地球曲率下沉量（米）：视线切线到曲面的偏离 ≈ d²/(2R)。 */
    double CurvatureDropM(double DistanceM, double LatDeg);

    /** WGS84 大地坐标转 ECEF（米，右手系：X 指向本初子午线与赤道交点）。 */
    Vec3 GeodeticToEcef(double LatDeg, double LonDeg, double AltM);

    /** 把大地坐标投影到以 Origin 为原点的局部 ENU 切平面（米）。 */
    Vec3 ToLocalEnu(double LatDeg, double LonDeg, double AltM,
                    double OriginLatDeg, double OriginLonDeg, double OriginAltM);

    /** DEM 网格：规则格网高程（米），可注入等效数据。 */
    struct FDemGrid
    {
        double MinLonDeg = 0.0, MinLatDeg = 0.0;
        double CellDeg = 0.0;              // 每格经纬度
        int32_t Width = 0, Height = 0;     // 列数/行数
        std::vector<float> Elevations;     // 行长 Width，共 Height 行
    };

    /** 双线性采样 DEM 高程（米）；越界返回 false。 */
    bool SampleElevation(const FDemGrid& Grid, double LonDeg, double LatDeg, double& OutAltM);

    /** 由 DEM 求坡度（度）：中心差分，取相邻格点高程梯度。 */
    double SlopeDegrees(const FDemGrid& Grid, int32_t X, int32_t Y);

    /** 局部地形起伏（米）：窗口内 max-min。 */
    double LocalReliefM(const FDemGrid& Grid, int32_t Cx, int32_t Cy, int32_t RadiusCells);

    /** 从扁平 CSV 解析 DEM（lon,lat,elev 或规则格网 header+elev 行）。 */
    bool ParseDemCsv(const std::string& CsvText, FDemGrid& OutGrid, std::string& OutError);
}
