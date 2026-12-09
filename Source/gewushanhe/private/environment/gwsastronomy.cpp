// Copyright HerryABU. All Rights Reserved.

#include "environment/gwsastronomy.h"

namespace
{
	constexpr double DegPerRad = 180.0 / PI;
	constexpr double RadPerDeg = PI / 180.0;

	double Norm360(double Degrees)
	{
		double Result = FMath::Fmod(Degrees, 360.0);
		if (Result < 0.0)
		{
			Result += 360.0;
		}
		return Result;
	}

	double Norm180(double Degrees)
	{
		double Result = Norm360(Degrees);
		if (Result > 180.0)
		{
			Result -= 360.0;
		}
		return Result;
	}

	FVector HorizontalFromEquatorial(double RightAscensionDeg, double DeclinationDeg, double LatitudeDeg, double SiderealDeg, double& OutElevationDeg, double& OutAzimuthDeg)
	{
		const double HourAngleRad = (SiderealDeg - RightAscensionDeg) * RadPerDeg;
		const double LatRad = LatitudeDeg * RadPerDeg;
		const double DecRad = DeclinationDeg * RadPerDeg;

		const double SinElevation = FMath::Sin(LatRad) * FMath::Sin(DecRad)
			+ FMath::Cos(LatRad) * FMath::Cos(DecRad) * FMath::Cos(HourAngleRad);
		OutElevationDeg = FMath::Asin(FMath::Clamp(SinElevation, -1.0, 1.0)) * DegPerRad;

		const double Y = FMath::Sin(HourAngleRad);
		const double X = FMath::Cos(HourAngleRad) * FMath::Sin(LatRad) - FMath::Tan(DecRad) * FMath::Cos(LatRad);
		OutAzimuthDeg = Norm360(FMath::Atan2(Y, X) * DegPerRad + 180.0);

		// 唯一的手性出口：方位角按右手（北=0、顺时针），矢量交给 GwsFrame 转 UE 左手。
		return GwsFrame::LeftHandedDirection(OutAzimuthDeg, OutElevationDeg);
	}

	double SaemundssonRefractionArcMinutes(double ElevationDeg)
	{
		if (ElevationDeg <= -0.575 || ElevationDeg >= 85.0)
		{
			return 0.0;
		}
		return 1.02 / FMath::Tan((ElevationDeg + 10.3 / (ElevationDeg + 5.11)) * RadPerDeg);
	}
}

FVector GwsFrame::LeftHandedDirection(double AzimuthDeg, double ElevationDeg)
{
	const double AzRad = AzimuthDeg * RadPerDeg;
	const double ElRad = ElevationDeg * RadPerDeg;
	const double CosEl = FMath::Cos(ElRad);
	return FVector(CosEl * FMath::Sin(AzRad), CosEl * FMath::Cos(AzRad), FMath::Sin(ElRad));
}

FVector GwsFrame::LeftHandedHorizontal(double AzimuthDeg)
{
	const double AzRad = AzimuthDeg * RadPerDeg;
	return FVector(FMath::Sin(AzRad), FMath::Cos(AzRad), 0.0);
}

void GwsFrame::RightHandedPolar(const FVector& UEDirection, double& OutAzimuthDeg, double& OutElevationDeg)
{
	const FVector Unit = UEDirection.GetSafeNormal();
	OutElevationDeg = FMath::Asin(FMath::Clamp(Unit.Z, -1.0, 1.0)) * DegPerRad;
	// atan2(X, Y) because azimuth is measured from +Y (north) towards +X (east).
	OutAzimuthDeg = Norm360(FMath::Atan2(Unit.X, Unit.Y) * DegPerRad);
}

FVector GwsFrame::LeftHandedPosition(const FVector& RightHandedPosition)
{
	const double Length = RightHandedPosition.Size();
	if (Length <= KINDA_SMALL_NUMBER)
	{
		return FVector::ZeroVector;
	}
	// 右手 +Z=上、+X/+Y 水平；解出方位角/仰角后复用唯一的手性出口 LeftHandedDirection。
	const double AzimuthDeg = Norm360(FMath::Atan2(RightHandedPosition.X, RightHandedPosition.Y) * DegPerRad);
	const double ElevationDeg = FMath::Asin(FMath::Clamp(RightHandedPosition.Z / Length, -1.0, 1.0)) * DegPerRad;
	return LeftHandedDirection(AzimuthDeg, ElevationDeg) * Length;
}

double GwsFrame::LeftHandedYaw(double AzimuthDeg)
{
	return Norm360(90.0 - AzimuthDeg);
}

double GwsFrame::RightHandedAzimuth(double UeYawDeg)
{
	return Norm360(UeYawDeg + 90.0);
}

FQuat GwsFrame::LeftHandedSpin(double SpinDeg)
{
	return FQuat(FVector::UpVector, FMath::DegreesToRadians(SpinDeg));
}

FQuat GwsFrame::LeftHandedTiltedSpin(const FQuat& BaseTiltQuat, double SpinDeg)
{
	return BaseTiltQuat * LeftHandedSpin(SpinDeg);
}

double GwsAstronomy::JulianDateFromUtc(const FDateTime& Utc)
{
	return 2440587.5 + static_cast<double>(Utc.ToUnixTimestamp()) / 86400.0;
}

FDateTime GwsAstronomy::UtcFromJulianDate(double JulianDay)
{
	const int64 UnixSeconds = static_cast<int64>(FMath::FloorToDouble((JulianDay - 2440587.5) * 86400.0));
	return FDateTime::FromUnixTimestamp(UnixSeconds);
}

double GwsAstronomy::ComputeSiderealTimeDeg(double JulianDay, double LongitudeDeg)
{
	const double T = (JulianDay - 2451545.0) / 36525.0;
	const double Gmst = 280.46061837 + 360.98564736629 * (JulianDay - 2451545.0)
		+ 0.000387933 * T * T - T * T * T / 38710000.0;
	return Norm360(Gmst + LongitudeDeg);
}

double GwsAstronomy::ComputeSolarDeclinationDeg(double JulianDay)
{
	const double T = (JulianDay - 2451545.0) / 36525.0;
	const double MeanLongitude = Norm360(280.46646 + T * (36000.76983 + T * 0.0003032));
	const double MeanAnomaly = Norm360(357.52911 + T * (35999.05029 - T * 0.0001537));
	const double Eccentricity = 0.016708634 - T * (0.000042037 + T * 0.0000001267);
	const double Center = FMath::Sin(MeanAnomaly * RadPerDeg) * (1.914602 - T * (0.004817 + T * 0.000014))
		+ FMath::Sin(2.0 * MeanAnomaly * RadPerDeg) * (0.019993 - T * 0.000101)
		+ FMath::Sin(3.0 * MeanAnomaly * RadPerDeg) * 0.000289;
	const double TrueLongitude = MeanLongitude + Center;
	const double Omega = 125.04 - 1934.136 * T;
	const double ApparentLongitude = TrueLongitude - 0.00569 - 0.00478 * FMath::Sin(Omega * RadPerDeg);
	const double MeanObliquity = 23.0 + (26.0 + (21.448 - T * (46.8150 + T * (0.00059 - T * 0.001813))) / 60.0) / 60.0;
	const double Obliquity = MeanObliquity + 0.00256 * FMath::Cos(Omega * RadPerDeg);
	return FMath::Asin(FMath::Sin(Obliquity * RadPerDeg) * FMath::Sin(ApparentLongitude * RadPerDeg)) * DegPerRad;
}

double GwsAstronomy::ComputeEquationOfTimeMinutes(double JulianDay)
{
	const double T = (JulianDay - 2451545.0) / 36525.0;
	const double MeanLongitude = Norm360(280.46646 + T * (36000.76983 + T * 0.0003032));
	const double Omega = 125.04 - 1934.136 * T;
	const double Obliquity = 23.439291 - 0.0130042 * T + 0.00256 * FMath::Cos(Omega * RadPerDeg);
	const double Declination = ComputeSolarDeclinationDeg(JulianDay);
	const double ApparentLongitude = Norm360(MeanLongitude - 0.00569 - 0.00478 * FMath::Sin(Omega * RadPerDeg));
	const double RightAscension = Norm360(FMath::Atan2(
		FMath::Cos(Obliquity * RadPerDeg) * FMath::Sin(ApparentLongitude * RadPerDeg),
		FMath::Cos(ApparentLongitude * RadPerDeg)) * DegPerRad);
	// Ignore the unused declination value but keep the computation explicit for future nutation terms.
	(void)Declination;
	return Norm180(MeanLongitude - 0.0057183 - RightAscension) * 4.0;
}

double GwsAstronomy::ComputeEarthSunDistanceAu(double JulianDay)
{
	const double T = (JulianDay - 2451545.0) / 36525.0;
	const double MeanAnomaly = Norm360(357.52911 + T * (35999.05029 - T * 0.0001537));
	const double Eccentricity = 0.016708634 - T * (0.000042037 + T * 0.0000001267);
	const double Center = FMath::Sin(MeanAnomaly * RadPerDeg) * (1.914602 - T * (0.004817 + T * 0.000014))
		+ FMath::Sin(2.0 * MeanAnomaly * RadPerDeg) * (0.019993 - T * 0.000101)
		+ FMath::Sin(3.0 * MeanAnomaly * RadPerDeg) * 0.000289;
	const double TrueAnomaly = (MeanAnomaly + Center) * RadPerDeg;
	return (1.000001018 * (1.0 - Eccentricity * Eccentricity)) / (1.0 + Eccentricity * FMath::Cos(TrueAnomaly));
}

double GwsAstronomy::ComputeSolarElevationDeg(double JulianDay, double LatitudeDeg, double LongitudeDeg)
{
	double Elevation = 0.0;
	double Azimuth = 0.0;
	const double Declination = ComputeSolarDeclinationDeg(JulianDay);
	const double T = (JulianDay - 2451545.0) / 36525.0;
	const double MeanLongitude = Norm360(280.46646 + T * (36000.76983 + T * 0.0003032));
	const double Omega = 125.04 - 1934.136 * T;
	const double ApparentLongitude = MeanLongitude - 0.00569 - 0.00478 * FMath::Sin(Omega * RadPerDeg);
	const double RightAscension = Norm360(FMath::Atan2(FMath::Cos(23.439291 * RadPerDeg) * FMath::Sin(ApparentLongitude * RadPerDeg), FMath::Cos(ApparentLongitude * RadPerDeg)) * DegPerRad);
	HorizontalFromEquatorial(RightAscension, Declination, LatitudeDeg, ComputeSiderealTimeDeg(JulianDay, LongitudeDeg), Elevation, Azimuth);
	return Elevation;
}

double GwsAstronomy::ComputeSolarAzimuthDeg(double JulianDay, double LatitudeDeg, double LongitudeDeg)
{
	double Elevation = 0.0;
	double Azimuth = 0.0;
	const double Declination = ComputeSolarDeclinationDeg(JulianDay);
	const double T = (JulianDay - 2451545.0) / 36525.0;
	const double MeanLongitude = Norm360(280.46646 + T * (36000.76983 + T * 0.0003032));
	const double Omega = 125.04 - 1934.136 * T;
	const double ApparentLongitude = MeanLongitude - 0.00569 - 0.00478 * FMath::Sin(Omega * RadPerDeg);
	const double RightAscension = Norm360(FMath::Atan2(FMath::Cos(23.439291 * RadPerDeg) * FMath::Sin(ApparentLongitude * RadPerDeg), FMath::Cos(ApparentLongitude * RadPerDeg)) * DegPerRad);
	HorizontalFromEquatorial(RightAscension, Declination, LatitudeDeg, ComputeSiderealTimeDeg(JulianDay, LongitudeDeg), Elevation, Azimuth);
	return Azimuth;
}

FGwsSunState GwsAstronomy::ComputeSun(double JulianDay, double LatitudeDeg, double LongitudeDeg, double AltitudeM)
{
	FGwsSunState State;
	State.JulianDay = JulianDay;
	State.DeclinationDeg = ComputeSolarDeclinationDeg(JulianDay);
	State.DistanceAu = ComputeEarthSunDistanceAu(JulianDay);

	const double T = (JulianDay - 2451545.0) / 36525.0;
	const double MeanLongitude = Norm360(280.46646 + T * (36000.76983 + T * 0.0003032));
	const double Omega = 125.04 - 1934.136 * T;
	const double MeanObliquity = 23.0 + (26.0 + (21.448 - T * (46.8150 + T * (0.00059 - T * 0.001813))) / 60.0) / 60.0;
	const double Obliquity = MeanObliquity + 0.00256 * FMath::Cos(Omega * RadPerDeg);
	const double ApparentLongitude = MeanLongitude - 0.00569 - 0.00478 * FMath::Sin(Omega * RadPerDeg);
	State.RightAscensionDeg = Norm360(FMath::Atan2(FMath::Cos(Obliquity * RadPerDeg) * FMath::Sin(ApparentLongitude * RadPerDeg), FMath::Cos(ApparentLongitude * RadPerDeg)) * DegPerRad);

	HorizontalFromEquatorial(State.RightAscensionDeg, State.DeclinationDeg, LatitudeDeg,
		ComputeSiderealTimeDeg(JulianDay, LongitudeDeg), State.ElevationDeg, State.AzimuthDeg);

	// Distant-observer dip correction (degrees) before atmospheric refraction.
	const double DipDeg = FMath::Sqrt(FMath::Max(AltitudeM, 0.0) / 6.4) / 60.0;
	State.RefractedElevationDeg = State.ElevationDeg - DipDeg + SaemundssonRefractionArcMinutes(State.ElevationDeg) / 60.0;

	const double EquationOfTime = ComputeEquationOfTimeMinutes(JulianDay);
	const double SolarNoonUtc = 12.0 - LongitudeDeg / 15.0 - EquationOfTime / 60.0;
	const double LatRad = LatitudeDeg * RadPerDeg;
	const double DecRad = State.DeclinationDeg * RadPerDeg;
	const double CosHourAngle = (FMath::Cos(90.833 * RadPerDeg) - FMath::Sin(LatRad) * FMath::Sin(DecRad))
		/ (FMath::Cos(LatRad) * FMath::Cos(DecRad));
	if (FMath::Abs(CosHourAngle) <= 1.0)
	{
		const double HalfDayDeg = FMath::Acos(FMath::Clamp(CosHourAngle, -1.0, 1.0)) * DegPerRad;
		const double HalfDayHours = HalfDayDeg / 15.0;
		State.SunriseUtcHours = Norm360((SolarNoonUtc - HalfDayHours) * 15.0) / 15.0;
		State.SunsetUtcHours = Norm360((SolarNoonUtc + HalfDayHours) * 15.0) / 15.0;
		State.DayLengthHours = 2.0 * HalfDayHours;
		State.SunriseHourAngleDeg = HalfDayDeg;
	}
	else
	{
		// No horizon crossing: polar day or polar night. With
		//   cos(H) = (cos(90.833) - sin(lat)sin(dec)) / (cos(lat)cos(dec))
		// a large positive sin(lat)sin(dec) (summer pole) drives cos(H) < -1:
		// the sun never sets -> polar day. cos(H) > 1 is polar night.
		const bool bPolarDay = CosHourAngle < -1.0;
		State.DayLengthHours = bPolarDay ? 24.0 : 0.0;
		State.SunriseHourAngleDeg = bPolarDay ? 180.0 : 0.0;
	}
	return State;
}

FGwsMoonState GwsAstronomy::ComputeMoon(double JulianDay, double LatitudeDeg, double LongitudeDeg)
{
	FGwsMoonState State;
	State.JulianDay = JulianDay;

	constexpr double SynodicMonthDays = 29.530588853;
	const double PhaseCycles = (JulianDay - 2451550.09765) / SynodicMonthDays;
	State.PhaseDeg = Norm360(FMath::Fmod(PhaseCycles, 1.0) * 360.0);
	State.IlluminationFraction = (1.0 - FMath::Cos(State.PhaseDeg * RadPerDeg)) * 0.5;

	const double D = JulianDay - 2451545.0;
	const double MeanAnomaly = Norm360(134.963 + 13.064993 * D) * RadPerDeg;
	const double AscendingNode = Norm360(93.272 + 13.229350 * D) * RadPerDeg;
	const double EclipticLongitude = Norm360(218.316 + 13.176396 * D + 6.289 * FMath::Sin(MeanAnomaly)) * RadPerDeg;
	const double EclipticLatitude = (5.128 * FMath::Sin(AscendingNode)) * RadPerDeg;
	State.DistanceKm = 385001.0 - 20905.0 * FMath::Cos(MeanAnomaly);

	const double ObliquityRad = 23.439291 * RadPerDeg;
	const double RightAscensionRad = FMath::Atan2(
		FMath::Sin(EclipticLongitude) * FMath::Cos(ObliquityRad) - FMath::Tan(EclipticLatitude) * FMath::Sin(ObliquityRad),
		FMath::Cos(EclipticLongitude));
	const double DeclinationRad = FMath::Asin(FMath::Clamp(
		FMath::Sin(EclipticLatitude) * FMath::Cos(ObliquityRad)
		+ FMath::Cos(EclipticLatitude) * FMath::Sin(ObliquityRad) * FMath::Sin(EclipticLongitude), -1.0, 1.0));

	HorizontalFromEquatorial(RightAscensionRad * DegPerRad, DeclinationRad * DegPerRad, LatitudeDeg,
		ComputeSiderealTimeDeg(JulianDay, LongitudeDeg), State.ElevationDeg, State.AzimuthDeg);
	return State;
}

bool GwsAstronomy::SolveKeplerEquation(double MeanAnomalyRad, double Eccentricity, double& OutEccentricAnomalyRad, int32 MaxIterations)
{
	double E = MeanAnomalyRad;
	for (int32 Iteration = 0; Iteration < MaxIterations; ++Iteration)
	{
		const double Function = E - Eccentricity * FMath::Sin(E) - MeanAnomalyRad;
		const double Derivative = 1.0 - Eccentricity * FMath::Cos(E);
		if (FMath::Abs(Derivative) < SMALL_NUMBER)
		{
			return false;
		}
		const double Delta = -Function / Derivative;
		E += Delta;
		if (FMath::Abs(Delta) < 1e-13)
		{
			OutEccentricAnomalyRad = E;
			return true;
		}
	}
	OutEccentricAnomalyRad = E;
	return false;
}

FVector GwsAstronomy::ComputeOrbitalPositionAu(const FGwsKeplerElements& Elements, double JulianDay)
{
	const double MeanMotionRadPerDay = 2.0 * PI / Elements.PeriodDays;
	const double ElapsedDays = JulianDay - Elements.EpochJulianDay;
	const double MeanAnomalyRad = Norm360(Elements.MeanAnomalyAtEpochDeg + MeanMotionRadPerDay * ElapsedDays * DegPerRad) * RadPerDeg;

	double EccentricAnomalyRad = 0.0;
	if (!SolveKeplerEquation(MeanAnomalyRad, FMath::Clamp(Elements.Eccentricity, 0.0, 0.99), EccentricAnomalyRad))
	{
		return FVector::ZeroVector;
	}

	const double CosE = FMath::Cos(EccentricAnomalyRad);
	const double SinE = FMath::Sin(EccentricAnomalyRad);
	const double XOrbital = Elements.SemiMajorAxisAu * (CosE - Elements.Eccentricity);
	const double YOrbital = Elements.SemiMajorAxisAu * FMath::Sqrt(1.0 - Elements.Eccentricity * Elements.Eccentricity) * SinE;

	const double Omega = Elements.RaanDeg * RadPerDeg;
	const double Argument = Elements.ArgumentOfPeriapsisDeg * RadPerDeg;
	const double Inclination = Elements.InclinationDeg * RadPerDeg;
	const double CosO = FMath::Cos(Omega);
	const double SinO = FMath::Sin(Omega);
	const double CosW = FMath::Cos(Argument);
	const double SinW = FMath::Sin(Argument);
	const double CosI = FMath::Cos(Inclination);
	const double SinI = FMath::Sin(Inclination);

	const double X = (CosO * CosW - SinO * SinW * CosI) * XOrbital + (-CosO * SinW - SinO * CosW * CosI) * YOrbital;
	const double Y = (SinO * CosW + CosO * SinW * CosI) * XOrbital + (-SinO * SinW + CosO * CosW * CosI) * YOrbital;
	const double Z = (SinW * SinI) * XOrbital + (CosW * SinI) * YOrbital;
	return FVector(X, Y, Z);
}
