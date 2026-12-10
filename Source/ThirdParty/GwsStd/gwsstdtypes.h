// Copyright HerryABU. All Rights Reserved.
// SPDX-License-Identifier: AGPL-3.0-or-later

#pragma once

// 纯 std 基础类型（零 UE 依赖）。所有 GwsStd 计算库共用。
#include <string>
#include <vector>
#include <map>
#include <set>
#include <cmath>
#include <cstdint>
#include <limits>
#include <algorithm>

/** 右手系三维向量（教学计算用，使用纯 std 向量）。 */
struct GwsStdVec3
{
	double X = 0.0, Y = 0.0, Z = 0.0;
	GwsStdVec3() = default;
	GwsStdVec3(double InX, double InY, double InZ) : X(InX), Y(InY), Z(InZ) {}
	static GwsStdVec3 ZeroVector() { return GwsStdVec3(0, 0, 0); }
	static GwsStdVec3 UpVector() { return GwsStdVec3(0, 0, 1); }
	GwsStdVec3 operator-(const GwsStdVec3& O) const { return GwsStdVec3(X - O.X, Y - O.Y, Z - O.Z); }
	GwsStdVec3 operator+(const GwsStdVec3& O) const { return GwsStdVec3(X + O.X, Y + O.Y, Z + O.Z); }
};

/** 空标识的纯 std 等价（空字符串）。 */
inline const std::string GwsStdNone = std::string();

/** 颜色（纯 std，纯 C++ 颜色表示）。 */
struct GwsStdLinearColor
{
	double R = 0.0, G = 0.0, B = 0.0, A = 1.0;
	static GwsStdLinearColor White() { return GwsStdLinearColor{1, 1, 1, 1}; }
};

namespace GwsStd
{
	template<typename T> inline T Clamp(T V, T Lo, T Hi) { return V < Lo ? Lo : (V > Hi ? Hi : V); }
	inline bool IsNearlyZero(double V, double Eps = 1e-8) { return std::abs(V) <= Eps; }
}
