// Copyright HerryABU. All Rights Reserved.
// SPDX-License-Identifier: AGPL-3.0-or-later

#pragma once

#include "CoreMinimal.h"

/**
 * PHY-SOUND 声学求解器（需求 7.A.3）。
 * 纯静态函数，不依赖 Actor/World，可在任意线程调用；全部 SI 单位、double 精度。
 * 覆盖：驻波/共振、多普勒、音速随温度、声强级 dB、干涉拍频。
 */
namespace GwsAcousticsSolver
{
	/** 干燥空气音速（T 摄氏度）：v = 331.3 * sqrt(1 + T / 273.15) m/s。 */
	GEWUSHANHE_API double SpeedOfSoundAirMps(double TemperatureCelsius);

	/**
	 * 驻波第 Harmonic 阶谐振频率（Hz）。
	 * bBothOpenOrClosed=true：两端同为开或同为闭，f_n = n*v/(2L)；
	 * false：一端开一端闭，f_n = (2n-1)*v/(4L)。Harmonic 从 1 起。
	 */
	GEWUSHANHE_API double StandingWaveFrequencyHz(int32 Harmonic, double LengthM, double SpeedMps, bool bBothEndsSame);

	/** 谐振腔基频（Hz），等价于 StandingWaveFrequencyHz(1, ...)。 */
	GEWUSHANHE_API double FundamentalFrequencyHz(double LengthM, double SpeedMps, bool bBothEndsSame);

	/**
	 * 多普勒频移（介质静止）。速度符号：观察者朝声源为正、声源朝观察者为正。
	 * f_obs = f_src * (v + v_obs) / (v - v_src)；分母 <= 0 时返回 0（激波，模型外）。
	 */
	GEWUSHANHE_API double DopplerFrequencyHz(double SourceFrequencyHz, double SoundSpeedMps,
		double ObserverTowardSourceMps, double SourceTowardObserverMps);

	/** 声强级 dB：L = 10*log10(I / I0)，I0 = 1e-12 W/m^2。 */
	GEWUSHANHE_API double SoundIntensityLevelDb(double IntensityWpm2);

	/** 声压级 dB：Lp = 20*log10(p / p0)，p0 = 2e-5 Pa。 */
	GEWUSHANHE_API double SoundPressureLevelDb(double PressurePascal);

	/** 拍频（Hz）= |f1 - f2|。 */
	GEWUSHANHE_API double BeatFrequencyHz(double Frequency1Hz, double Frequency2Hz);

	GEWUSHANHE_API FString SolverVersion();
}
