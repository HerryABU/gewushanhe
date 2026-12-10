// Copyright HerryABU. All Rights Reserved.
// SPDX-License-Identifier: AGPL-3.0-or-later

#pragma once

// 纯 std 基础类型（零 UE 依赖）。所有 SciCore 计算库共用。
#include <string>
#include <vector>
#include <map>
#include <set>
#include <cmath>
#include <cstdint>
#include <limits>
#include <algorithm>
#include <cctype>

/** 右手系三维向量（教学计算用，使用纯 std 向量）。 */
struct Vec3
{
	double X = 0.0, Y = 0.0, Z = 0.0;
	Vec3() = default;
	Vec3(double InX, double InY, double InZ) : X(InX), Y(InY), Z(InZ) {}
	static Vec3 ZeroVector() { return Vec3(0, 0, 0); }
	static Vec3 UpVector() { return Vec3(0, 0, 1); }
	Vec3 operator-(const Vec3& O) const { return Vec3(X - O.X, Y - O.Y, Z - O.Z); }
	Vec3 operator+(const Vec3& O) const { return Vec3(X + O.X, Y + O.Y, Z + O.Z); }
};

/** 空标识的纯 std 等价（空字符串）。 */
inline const std::string NoneId = std::string();

/** 颜色（纯 std，纯 C++ 颜色表示）。 */
struct Color
{
	double R = 0.0, G = 0.0, B = 0.0, A = 1.0;
	static Color White() { return Color{1, 1, 1, 1}; }
};

namespace mathx
{
	template<typename T> inline T Clamp(T V, T Lo, T Hi) { return V < Lo ? Lo : (V > Hi ? Hi : V); }
	inline bool IsNearlyZero(double V, double Eps = 1e-8) { return std::abs(V) <= Eps; }
}
