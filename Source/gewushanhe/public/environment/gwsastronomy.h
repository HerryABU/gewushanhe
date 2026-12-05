// Copyright HerryABU. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "gwsgeotypes.h"

/** J2000 orbital elements. Angles in degrees, distances in AU, period in days. */
struct FGwsKeplerElements
{
	double SemiMajorAxisAu = 1.0;
	double Eccentricity = 0.0;
	double InclinationDeg = 0.0;
	double RaanDeg = 0.0;
	double ArgumentOfPeriapsisDeg = 0.0;
	double MeanAnomalyAtEpochDeg = 0.0;
	double EpochJulianDay = 2451545.0;
	double PeriodDays = 365.256363;
};

namespace GwsAstronomy
{
	GEWUSHANHE_API double JulianDateFromUtc(const FDateTime& Utc);
	GEWUSHANHE_API FDateTime UtcFromJulianDate(double JulianDay);

	GEWUSHANHE_API double ComputeSolarDeclinationDeg(double JulianDay);
	GEWUSHANHE_API double ComputeEquationOfTimeMinutes(double JulianDay);
	GEWUSHANHE_API double ComputeEarthSunDistanceAu(double JulianDay);
	GEWUSHANHE_API double ComputeSolarElevationDeg(double JulianDay, double LatitudeDeg, double LongitudeDeg);
	GEWUSHANHE_API double ComputeSolarAzimuthDeg(double JulianDay, double LatitudeDeg, double LongitudeDeg);
	GEWUSHANHE_API FGwsSunState ComputeSun(double JulianDay, double LatitudeDeg, double LongitudeDeg, double AltitudeM);
	GEWUSHANHE_API FGwsMoonState ComputeMoon(double JulianDay, double LatitudeDeg, double LongitudeDeg);

	/** Solves M = E - e sin(E) with Newton iteration. Returns false if it does not converge. */
	GEWUSHANHE_API bool SolveKeplerEquation(double MeanAnomalyRad, double Eccentricity, double& OutEccentricAnomalyRad, int32 MaxIterations = 32);

	/** Heliocentric ecliptic position in AU from Kepler elements. */
	GEWUSHANHE_API FVector ComputeOrbitalPositionAu(const FGwsKeplerElements& Elements, double JulianDay);

	/** Sidereal time in degrees, GMST when LongitudeDeg = 0. */
	GEWUSHANHE_API double ComputeSiderealTimeDeg(double JulianDay, double LongitudeDeg);
}
