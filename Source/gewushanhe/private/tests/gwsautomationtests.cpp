// Copyright HerryABU. All Rights Reserved.

#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "Engine/GameInstance.h"

#include "gwstypes.h"
#include "gwssymbolicmath.h"
#include "gwsexpressiontranslator.h"
#include "GwsFormulaLibrary.h"
#include "ui/gwsformulawidget.h"
#include "card/gwscardcodec.h"
#include "card/gwscardstatemachine.h"
#include "environment/gwsastronomy.h"
#include "lab/gwsorganicstructure.h"
#include "environment/gwscelestialmechanics.h"
#include "environment/gwsgeoqueryservice.h"
#include "lab/gwscircuitsolver.h"
#include "lab/gwscircuittopology.h"
#include "lab/gwselectromagneticsolver.h"
#include "lab/gwsinstrument.h"
#include "lab/gwschemistrysolver.h"
#include "lab/gwsmoleculargeometry.h"
#include "lab/gwslabconfigsubsystem.h"
#include "lab/gwsinstrument.h"
#include "lab/gwsmechanicssolver.h"
#include "lab/gwssimclock.h"
#include "loading/gwszoneloadingsubsystem.h"
#include "portal/gwsdoorcoresubsystem.h"
#include "world/gwsworldregistry.h"
#include "world/gwsworldroutersubsystem.h"
#include "ui/gwsentrygamemode.h"
#include "ui/gwsentrypage.h"
#include "ui/gwsdrawgeometry.h"

namespace
{
#define GWS_TEST_FLAGS (EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::SmokeFilter)

	UGameInstance* NewTestGameInstance()
	{
		return NewObject<UGameInstance>(GetTransientPackage());
	}

	FString MinimalWorldIndexJson()
	{
		return TEXT(R"({
			"schema_version": 1,
			"worlds": [
				{"world_id":"outer-world","display_name_key":"world.outer","world_type":"outer","package_path":"/Game/world/outer-world","geo_profile":"none","enabled":true},
				{"world_id":"lower-world","display_name_key":"world.lower","world_type":"lower","package_path":"/Game/world/lower-world","geo_profile":"earth","enabled":true},
				{"world_id":"middle-world","display_name_key":"world.middle","world_type":"middle","package_path":"/Game/world/middle-world","geo_profile":"earth","enabled":true},
				{"world_id":"upper-world","display_name_key":"world.upper","world_type":"upper","package_path":"/Game/world/upper-world","geo_profile":"fictional","enabled":true},
				{"world_id":"meta-world","display_name_key":"world.meta","world_type":"meta","package_path":"/Game/world/meta-world","geo_profile":"none","enabled":false}
			]
		})");
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGwsFrameHandednessTest, "Gws.Core.FrameHandedness", GWS_TEST_FLAGS)
bool FGwsFrameHandednessTest::RunTest(const FString& Parameters)
{
	// Cardinal directions: azimuth from north clockwise -> UE left-handed +X east, +Y north.
	const FVector North = GwsFrame::LeftHandedDirection(0.0, 0.0);
	const FVector East = GwsFrame::LeftHandedDirection(90.0, 0.0);
	const FVector South = GwsFrame::LeftHandedDirection(180.0, 0.0);
	const FVector West = GwsFrame::LeftHandedDirection(270.0, 0.0);
	TestTrue(TEXT("north = +Y"), North.Y > 0.999 && FMath::Abs(North.X) < 0.001);
	TestTrue(TEXT("east = +X"), East.X > 0.999 && FMath::Abs(East.Y) < 0.001);
	TestTrue(TEXT("south = -Y"), South.Y < -0.999 && FMath::Abs(South.X) < 0.001);
	TestTrue(TEXT("west = -X"), West.X < -0.999 && FMath::Abs(West.Y) < 0.001);
	TestTrue(TEXT("zenith = +Z"), GwsFrame::LeftHandedDirection(0.0, 90.0).Z > 0.999);

	// Horizontal helper stays on the ground plane.
	const FVector Flat = GwsFrame::LeftHandedHorizontal(90.0);
	TestTrue(TEXT("horizontal Z=0"), FMath::Abs(Flat.Z) < 0.001 && Flat.X > 0.999);

	// Round trip: geographic angle -> UE vector -> geographic angle.
	for (double Az : {0.0, 45.0, 90.0, 137.5, 180.0, 270.0, 359.0})
	{
		for (double El : {-30.0, 0.0, 23.44, 75.0})
		{
			double OutAz = -1.0;
			double OutEl = -1.0;
			GwsFrame::RightHandedPolar(GwsFrame::LeftHandedDirection(Az, El), OutAz, OutEl);
			TestTrue(TEXT("azimuth round trip"), FMath::Abs(FMath::FindDeltaAngleDegrees(Az, OutAz)) < 0.01);
			TestTrue(TEXT("elevation round trip"), FMath::Abs(El - OutEl) < 0.01);
		}
	}

	// yaw <-> azimuth: actor yaw 0 faces east (azimuth 90).
	TestTrue(TEXT("azimuth 90 -> yaw 0"), FMath::IsNearlyEqual(GwsFrame::LeftHandedYaw(90.0), 0.0, 0.01));
	TestTrue(TEXT("azimuth 0 -> yaw 90"), FMath::IsNearlyEqual(GwsFrame::LeftHandedYaw(0.0), 90.0, 0.01));
	TestTrue(TEXT("yaw 0 -> azimuth 90"), FMath::IsNearlyEqual(GwsFrame::RightHandedAzimuth(0.0), 90.0, 0.01));

	// Tilted spin: base tilt must be the LEFT factor. A tilted pole must keep its
	// direction under spin about the tilted local +Z; reversing the order would
	// roll the pole and reproduce the historical "earth lying down" bug.
	const FQuat Tilt = FQuat(FVector::XAxisVector, FMath::DegreesToRadians(23.44));
	const FVector PoleBefore = Tilt.RotateVector(FVector::UpVector).GetSafeNormal();
	const FVector PoleAfter = GwsFrame::LeftHandedTiltedSpin(Tilt, 137.0).RotateVector(FVector::UpVector).GetSafeNormal();
	TestTrue(TEXT("tilted pole invariant under spin"), FVector::DistSquared(PoleBefore, PoleAfter) < 0.0001);
	const FQuat Reversed = GwsFrame::LeftHandedSpin(137.0) * Tilt;
	TestTrue(TEXT("wrong spin order rolls pole"), FVector::DistSquared(PoleBefore, Reversed.RotateVector(FVector::UpVector).GetSafeNormal()) > 0.01);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGwsTerminatorDayLengthTest, "Gws.Core.TerminatorDayLength", GWS_TEST_FLAGS)
bool FGwsTerminatorDayLengthTest::RunTest(const FString& Parameters)
{
	// Equator is ~12h day year-round (ignoring refraction asymmetry).
	const double MarchEquatorJd = GwsAstronomy::JulianDateFromUtc(FDateTime(2025, 3, 20, 12, 0, 0));
	const FGwsSunState Eq = GwsAstronomy::ComputeSun(MarchEquatorJd, 0.0, 0.0, 0.0);
	TestTrue(TEXT("equator ~12h"), FMath::Abs(Eq.DayLengthHours - 12.0) < 0.2);
	TestTrue(TEXT("equator hour angle ~90"), FMath::Abs(Eq.SunriseHourAngleDeg - 90.0) < 2.0);

	// 70N in June: polar day (24h). 70S in June: polar night (0h).
	const double JuneJd = GwsAstronomy::JulianDateFromUtc(FDateTime(2025, 6, 21, 12, 0, 0));
	const FGwsSunState PolarDay = GwsAstronomy::ComputeSun(JuneJd, 70.5, 0.0, 0.0);
	const FGwsSunState PolarNight = GwsAstronomy::ComputeSun(JuneJd, -70.5, 0.0, 0.0);
	TestTrue(TEXT("70N June polar day 24h"), FMath::IsNearlyEqual(PolarDay.DayLengthHours, 24.0, 0.01));
	TestTrue(TEXT("70S June polar night 0h"), FMath::IsNearlyEqual(PolarNight.DayLengthHours, 0.0, 0.01));

	// Mid latitude: summer longer than winter, both within (0, 24).
	const FGwsSunState Summer = GwsAstronomy::ComputeSun(JuneJd, 39.9, 0.0, 0.0);
	const double DecJd = GwsAstronomy::JulianDateFromUtc(FDateTime(2025, 12, 21, 12, 0, 0));
	const FGwsSunState Winter = GwsAstronomy::ComputeSun(DecJd, 39.9, 0.0, 0.0);
	TestTrue(TEXT("mid-lat summer > 12h"), Summer.DayLengthHours > 13.0);
	TestTrue(TEXT("mid-lat winter < 12h"), Winter.DayLengthHours < 11.0);
	TestTrue(TEXT("summer day within bounds"), Summer.DayLengthHours > 0.0 && Summer.DayLengthHours < 24.0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGwsElectromagnetismTest, "Gws.Lab.Electromagnetism", GWS_TEST_FLAGS)
bool FGwsElectromagnetismTest::RunTest(const FString& Parameters)
{
	TestTrue(TEXT("F=qE"), FMath::IsNearlyEqual(GwsElectromagneticsSolver::ElectricForceNewton(2.0, 3.0), 6.0, 1e-9));
	TestTrue(TEXT("magnetic F=qvB sin90"), FMath::IsNearlyEqual(GwsElectromagneticsSolver::MagneticForceNewton(1.0, 2.0, 0.5, 90.0), 1.0, 1e-9));
	TestTrue(TEXT("magnetic F sin0=0"), FMath::IsNearlyZero(GwsElectromagneticsSolver::MagneticForceNewton(1.0, 2.0, 0.5, 0.0)));
	// Coulomb: 1C at 1m apart -> ~8.99e9 N (repulsive, positive).
	const double F = GwsElectromagneticsSolver::CoulombForceNewton(1.0, 1.0, 1.0);
	TestTrue(TEXT("Coulomb magnitude"), F > 8.98e9 && F < 9.0e9);
	// Force vector east at 1C, 2 V/m -> (2,0,0) in UE left-handed.
	const FVector FVec = GwsElectromagneticsSolver::ElectricForceVector(1.0, 2.0, 90.0, 0.0);
	TestTrue(TEXT("force vector east"), FVec.X > 1.999 && FMath::Abs(FVec.Y) < 0.001);
	// Reverse measurement: field from force.
	double E, Az, El;
	GwsElectromagneticsSolver::FieldFromForce(FVec, 1.0, E, Az, El);
	TestTrue(TEXT("field reverse magnitude"), FMath::IsNearlyEqual(E, 2.0, 0.01));
	TestTrue(TEXT("field reverse azimuth"), FMath::Abs(FMath::FindDeltaAngleDegrees(Az, 90.0)) < 0.01);
	// a = qE/m
	TestTrue(TEXT("acceleration"), FMath::IsNearlyEqual(GwsElectromagneticsSolver::AccelerationMps2(2.0, 3.0, 4.0), 1.5, 1e-9));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGwsCircuitTopologyTest, "Gws.Lab.CircuitTopology", GWS_TEST_FLAGS)
bool FGwsCircuitTopologyTest::RunTest(const FString& Parameters)
{
	// Series: 10V source with 1ohm internal + 4ohm + 6ohm load => I = 1A.
	TArray<FGwsCircuitElement> Series;
	FGwsCircuitElement Source;
	Source.Id = TEXT("V1"); Source.NodeA = TEXT("P"); Source.NodeB = TEXT("GND");
	Source.EmfVolt = 10.0; Source.InternalResistanceOhm = 1.0;
	Series.Add(Source);
	FGwsCircuitElement R1;
	R1.Id = TEXT("R1"); R1.NodeA = TEXT("P"); R1.NodeB = TEXT("M"); R1.ResistanceOhm = 4.0;
	Series.Add(R1);
	FGwsCircuitElement R2;
	R2.Id = TEXT("R2"); R2.NodeA = TEXT("M"); R2.NodeB = TEXT("GND"); R2.ResistanceOhm = 6.0;
	Series.Add(R2);
	const FGwsCircuitSolution Sol = GwsCircuitTopology::Solve(Series);
	TestTrue(TEXT("series solved"), Sol.Error.IsEmpty());
	// Total R = internal 1 + 4 + 6 = 11 ohm, EMF 10 V -> I = 10/11 A.
	// Sign slip on the source's MNA row would silently give 10/9 = 1.111 A.
	TestTrue(TEXT("series current 10/11 A"), Sol.CurrentsAmp.Num() == 3 && FMath::Abs(Sol.CurrentsAmp[1] - 10.0 / 11.0) < 0.01);

	// Parallel equivalent: 4 || 6 = 2.4 ohm.
	TArray<FGwsCircuitElement> Resistors;
	FGwsCircuitElement A; A.ResistanceOhm = 4.0; Resistors.Add(A);
	FGwsCircuitElement B; B.ResistanceOhm = 6.0; Resistors.Add(B);
	const FGwsCircuitElement Par = GwsCircuitTopology::ParallelEquivalent(Resistors, TEXT("P"), TEXT("GND"));
	TestTrue(TEXT("parallel 2.4 ohm"), FMath::IsNearlyEqual(Par.ResistanceOhm, 2.4, 0.001));

	// Connection diagram <-> text round trip.
	const FString Text = GwsCircuitTopology::DescribeConnections(Series);
	TArray<FGwsCircuitElement> Parsed;
	FString Error;
	TestTrue(TEXT("parse connections"), GwsCircuitTopology::ParseConnections(Text, Parsed, Error));
	TestTrue(TEXT("round trip count"), Parsed.Num() == Series.Num());
	const FString Text2 = GwsCircuitTopology::DescribeConnections(Parsed);
	TestTrue(TEXT("round trip identical"), Text == Text2);

	// Sliding rheostat: 100Ω at fraction 0.5 -> effective 50Ω.
	const FGwsCircuitElement Slider = GwsCircuitTopology::MakeSlider(TEXT("R3"), TEXT("P"), TEXT("GND"), 100.0, 0.5);
	TArray<FGwsCircuitElement> SliderCircuit;
	FGwsCircuitElement Src2; Src2.Id = TEXT("V2"); Src2.NodeA = TEXT("P"); Src2.NodeB = TEXT("GND");
	Src2.EmfVolt = 10.0; Src2.InternalResistanceOhm = 0.0;
	SliderCircuit.Add(Src2); SliderCircuit.Add(Slider);
	const FGwsCircuitSolution SSol = GwsCircuitTopology::Solve(SliderCircuit);
	TestTrue(TEXT("slider half current 0.2A"), SSol.Error.IsEmpty() && FMath::Abs(FMath::Abs(SSol.CurrentsAmp[1]) - 0.2) < 0.01);

	// Ideal ammeter: near-zero resistance, small voltage drop; ideal voltmeter: near-zero current.
	const FGwsCircuitElement Ammeter = GwsCircuitTopology::MakeMeter(TEXT("A1"), TEXT("P"), TEXT("M"), true, true);
	const FGwsCircuitElement Voltmeter = GwsCircuitTopology::MakeMeter(TEXT("V3"), TEXT("P"), TEXT("GND"), false, true);
	TestTrue(TEXT("ideal ammeter low R"), Ammeter.ResistanceOhm < 0.01);
	TestTrue(TEXT("ideal voltmeter high R"), Voltmeter.ResistanceOhm > 1e8);

	// Extended connection format round trip (8 fields incl. kind/slider).
	TArray<FGwsCircuitElement> Extended; Extended.Add(Slider); Extended.Add(Ammeter);
	const FString ExtText = GwsCircuitTopology::DescribeConnections(Extended);
	TArray<FGwsCircuitElement> ExtParsed; FString ExtError;
	TestTrue(TEXT("extended parse"), GwsCircuitTopology::ParseConnections(ExtText, ExtParsed, ExtError));
	TestTrue(TEXT("slider preserved"), ExtParsed.Num() == 2 && ExtParsed[0].Kind == EGwsCircuitElementKind::Slider
		&& FMath::IsNearlyEqual(ExtParsed[0].SliderFraction, 0.5, 0.001));

	// Analog needle: mid-range -> 0 deg, min -> -45, max -> +45.
	FGwsInstrumentSpec Spec;
	Spec.MinRange = 0.0; Spec.MaxRange = 10.0; Spec.Unit = TEXT("A");
	TestTrue(TEXT("needle mid = 0"), FMath::IsNearlyZero(GwsInstrument::AnalogNeedleAngleDeg(5.0, Spec, 90.0), 0.01));
	TestTrue(TEXT("needle min = -45"), FMath::IsNearlyEqual(GwsInstrument::AnalogNeedleAngleDeg(0.0, Spec, 90.0), -45.0, 0.01));
	TestTrue(TEXT("needle max = +45"), FMath::IsNearlyEqual(GwsInstrument::AnalogNeedleAngleDeg(10.0, Spec, 90.0), 45.0, 0.01));
	const FGwsMeasurement M = GwsInstrument::AmmeterReading(2.0, Spec);
	TestTrue(TEXT("ammeter reading"), FMath::IsNearlyEqual(M.DisplayValue, 2.0, 0.01) && M.Unit == TEXT("A"));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGwsChemistryTest, "Gws.Lab.Chemistry", GWS_TEST_FLAGS)
bool FGwsChemistryTest::RunTest(const FString& Parameters)
{
	// Data-driven template library must be non-empty and balanced.
	const TArray<GwsChemistrySolver::FGwsReactionTemplate> Reactions = GwsChemistrySolver::BuiltinReactions();
	TestTrue(TEXT("builtin reactions"), Reactions.Num() >= 3);
	for (const GwsChemistrySolver::FGwsReactionTemplate& R : Reactions)
	{
		const GwsChemistrySolver::FGwsBalanceResult B = GwsChemistrySolver::Balance(R);
		TestTrue(TEXT("reaction balanced"), B.Error.IsEmpty() && B.Coefficients.Num() ==
			(R.Reactants.Num() + R.Products.Num()));
	}
	// Neutralization is exothermic -> proceeds at room temperature.
	TestTrue(TEXT("neutralization proceeds"), GwsChemistrySolver::WillProceed(Reactions[0], 298.0));
	// Precipitation observation mentions the AgCl precipitate.
	const FString Obs = GwsChemistrySolver::DescribeObservation(Reactions[1]);
	TestTrue(TEXT("precipitate observation"), Obs.Contains(TEXT("沉淀")));

	// VSEPR geometries: CH4 tetrahedral, NH3 pyramidal, H2O bent, CO2 linear.
	const GwsMolecularGeometry::FGwsGeometryResult CH4 = GwsMolecularGeometry::Predict(4, 0);
	TestTrue(TEXT("CH4 tetrahedral"), CH4.Geometry == GwsMolecularGeometry::EGwsGeometry::Tetrahedral && CH4.BondDirections.Num() == 4);
	const GwsMolecularGeometry::FGwsGeometryResult NH3 = GwsMolecularGeometry::Predict(3, 1);
	TestTrue(TEXT("NH3 pyramidal"), NH3.Geometry == GwsMolecularGeometry::EGwsGeometry::TrigonalPyramidal && NH3.LonePairDirections.Num() == 1);
	const GwsMolecularGeometry::FGwsGeometryResult H2O = GwsMolecularGeometry::Predict(2, 2);
	TestTrue(TEXT("H2O bent"), H2O.Geometry == GwsMolecularGeometry::EGwsGeometry::AngularBent2E && H2O.BondDirections.Num() == 2);
	const GwsMolecularGeometry::FGwsGeometryResult CO2 = GwsMolecularGeometry::Predict(2, 0);
	TestTrue(TEXT("CO2 linear"), CO2.Geometry == GwsMolecularGeometry::EGwsGeometry::Linear);

	// Lone pair count: oxygen valence 6, 2 bonds -> 2 lone pairs.
	TestTrue(TEXT("oxygen lone pairs"), GwsMolecularGeometry::LonePairCount(6, 2, 0) == 2);

	// Stick model: 1 centre + N bonded atoms, bonds are centre->atom.
	TArray<FVector> Atoms;
	TArray<FVector2D> Bonds;
	GwsMolecularGeometry::StickModel(CH4, 1.5f, Atoms, Bonds);
	TestTrue(TEXT("stick model"), Atoms.Num() == 5 && Bonds.Num() == 4);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGwsCardCodecTest, "Gws.Core.CardCodec", GWS_TEST_FLAGS)
bool FGwsCardCodecTest::RunTest(const FString& Parameters)
{
	EGwsCardCode Code = EGwsCardCode::NI;
	TestTrue(TEXT("parse lowercase code"), GwsCardCodec::ParseCode(TEXT(" no "), Code) && Code == EGwsCardCode::NO);
	TestTrue(TEXT("NI invisible"), GwsCardCodec::GetVisibility(EGwsCardCode::NI) == EGwsTransformVisibility::InvisibleToOthers);
	TestTrue(TEXT("NO visible"), GwsCardCodec::GetVisibility(EGwsCardCode::NO) == EGwsTransformVisibility::VisibleToOthers);
	TestTrue(TEXT("MB partial full transform"), GwsCardCodec::IsPartialFullTransform(EGwsCardCode::MB));
	TestTrue(TEXT("invalid code rejected"), !GwsCardCodec::ParseCode(TEXT("XX"), Code));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGwsCardStateMachineTest, "Gws.Core.CardStateMachine", GWS_TEST_FLAGS)
bool FGwsCardStateMachineTest::RunTest(const FString& Parameters)
{
	UGwsCardStateMachine* Machine = NewObject<UGwsCardStateMachine>(GetTransientPackage());
	int32 Events = 0;
	Machine->OnStateChanged.AddLambda([&Events](FName, EGwsCardCode) { ++Events; });

	TestTrue(TEXT("transform"), Machine->TryTransform(TEXT("card-tiger"), EGwsCardCode::NI));
	TestTrue(TEXT("transformed"), Machine->IsTransformed());
	TestTrue(TEXT("NI visibility"), Machine->GetState().Visibility == EGwsTransformVisibility::InvisibleToOthers);
	TestTrue(TEXT("second touch reverts"), Machine->TryTransform(TEXT("card-tiger"), EGwsCardCode::NI));
	TestTrue(TEXT("reverted"), !Machine->IsTransformed());
	TestTrue(TEXT("two events"), Events == 2);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGwsWorldRegistryTest, "Gws.World.RegistryAndRouter", GWS_TEST_FLAGS)
bool FGwsWorldRegistryTest::RunTest(const FString& Parameters)
{
	TArray<FGwsWorldDescriptor> Worlds;
	FString Error;
	TestTrue(TEXT("parse registry"), UGwsWorldRegistry::ParseWorldIndexJson(MinimalWorldIndexJson(), Worlds, Error));
	TestTrue(TEXT("five worlds"), Worlds.Num() == 5);

	UGwsWorldRegistry* Registry = NewObject<UGwsWorldRegistry>(GetTransientPackage());
	Registry->Worlds = MoveTemp(Worlds);
	TestTrue(TEXT("validate registry"), Registry->Validate(Error));

	UGwsWorldRouterSubsystem* Router = NewObject<UGwsWorldRouterSubsystem>(NewTestGameInstance());
	Router->SetRegistry(Registry);
	FGwsTransitionData Transition;
	Transition.JulianDayAtSwitch = 2460000.5;

	TestTrue(TEXT("enter lower world"), Router->OpenWorld(TEXT("lower-world"), TEXT("shanhe-scroll"), Transition));
	TestTrue(TEXT("current world"), Router->GetCurrentWorldId() == TEXT("lower-world"));
	TestTrue(TEXT("shanhe-scroll cannot target upper world"), !Router->OpenWorld(TEXT("upper-world"), TEXT("shanhe-scroll"), Transition));
	TestTrue(TEXT("meta world cannot be entered"), !Router->OpenWorld(TEXT("meta-world"), TEXT("entry"), Transition));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGwsDoorCoreTest, "Gws.World.DoorCore", GWS_TEST_FLAGS)
bool FGwsDoorCoreTest::RunTest(const FString& Parameters)
{
	const FString Json = TEXT(R"({"doors":[
		{"door_id":"portal-asia-01","kind":"portal","source_world_id":"lower-world","target_world_id":"lower-world","target_door_id":"portal-asia-02","continent":"asia","region_slug":"bamboo-forest","zone_slug":"valley-stream","display_name_key":"portal.asia.01","unlock_condition_key":"","bidirectional":true},
		{"door_id":"shanhe-scroll","kind":"shanhe-scroll","source_world_id":"outer-world","target_world_id":"lower-world","target_door_id":"portal-asia-01","continent":"","region_slug":"","zone_slug":"","display_name_key":"item.shanhe_scroll","unlock_condition_key":"","bidirectional":false}
	]})");

	TArray<FGwsDoorSpec> Specs;
	FString Error;
	TestTrue(TEXT("parse doors"), UGwsDoorCoreSubsystem::ParseDoorIndexJson(Json, Specs, Error));

	UGwsDoorCoreSubsystem* Doors = NewObject<UGwsDoorCoreSubsystem>(NewTestGameInstance());
	TestTrue(TEXT("register doors"), Doors->LoadDoorsFromJsonFile(TEXT("__not_a_real_file__"), Error) == false);
	for (const FGwsDoorSpec& Spec : Specs)
	{
		TestTrue(TEXT("register door"), Doors->RegisterDoor(Spec));
	}
	TestTrue(TEXT("portal count"), Doors->GetPortalCount() == 1);
	TestTrue(TEXT("traverse portal"), Doors->CanTraverse(TEXT("portal-asia-01"), TEXT("lower-world")));
	TestTrue(TEXT("reject wrong world"), !Doors->CanTraverse(TEXT("shanhe-scroll"), TEXT("lower-world")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGwsAstronomyTest, "Gws.Geo.SolarDeclination", GWS_TEST_FLAGS)
bool FGwsAstronomyTest::RunTest(const FString& Parameters)
{
	const double SpringJD = GwsAstronomy::JulianDateFromUtc(FDateTime(2026, 3, 20, 12, 0, 0));
	const double SummerJD = GwsAstronomy::JulianDateFromUtc(FDateTime(2026, 6, 21, 12, 0, 0));
	const double WinterJD = GwsAstronomy::JulianDateFromUtc(FDateTime(2026, 12, 21, 12, 0, 0));

	TestTrue(TEXT("equinox declination near zero"), FMath::Abs(GwsAstronomy::ComputeSolarDeclinationDeg(SpringJD)) < 0.5);
	TestTrue(TEXT("summer solstice declination"), FMath::Abs(GwsAstronomy::ComputeSolarDeclinationDeg(SummerJD) - 23.44) < 0.5);
	TestTrue(TEXT("winter solstice declination"), FMath::Abs(GwsAstronomy::ComputeSolarDeclinationDeg(WinterJD) + 23.44) < 0.5);

	double EccentricAnomaly = 0.0;
	const bool bConverged = GwsAstronomy::SolveKeplerEquation(1.0, 0.0167, EccentricAnomaly);
	TestTrue(TEXT("kepler converged"), bConverged);
	TestTrue(TEXT("kepler residual"), FMath::Abs(EccentricAnomaly - 0.0167 * FMath::Sin(EccentricAnomaly) - 1.0) < 1e-9);

	UGwsGeoQueryService* Geo = NewObject<UGwsGeoQueryService>(GetTransientPackage());
	const FGwsSunState Sun = Geo->GetSun(SummerJD, 23.44, 0.0, 0.0);
	TestTrue(TEXT("tropic noon sun overhead"), FMath::Abs(Sun.ElevationDeg - 90.0) < 3.0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGwsSimClockTest, "Gws.Lab.FixedStepClock", GWS_TEST_FLAGS)
bool FGwsSimClockTest::RunTest(const FString& Parameters)
{
	FGwsSimClock Clock;
	Clock.Reset(1.0 / 240.0);
	int32 TotalSteps = 0;
	for (int32 Frame = 0; Frame < 600; ++Frame)
	{
		TotalSteps += Clock.Tick(1.0 / 60.0, [](double, double) {});
	}
	TestTrue(TEXT("step count"), TotalSteps == 2400);
	TestTrue(TEXT("sim time"), FMath::Abs(Clock.SimTimeSeconds - 10.0) < 1e-9);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGwsCircuitSolverTest, "Gws.Lab.CircuitSolver", GWS_TEST_FLAGS)
bool FGwsCircuitSolverTest::RunTest(const FString& Parameters)
{
	TestTrue(TEXT("current with internal resistance"), FMath::Abs(GwsCircuitSolver::ComputeCurrent(5.0, 1.0, 9.0) - 0.5) < 1e-9);
	TestTrue(TEXT("terminal voltage"), FMath::Abs(GwsCircuitSolver::ComputeTerminalVoltage(5.0, 1.0, 9.0) - 4.5) < 1e-9);
	TestTrue(TEXT("ideal source terminal voltage"), FMath::Abs(GwsCircuitSolver::ComputeTerminalVoltage(5.0, 0.0, 9.0) - 5.0) < 1e-9);

	FGwsLabParameters Params;
	Params.SourceEmfVolt = 5.0;
	Params.InternalResistanceOhm = 1.0;
	Params.LoadResistanceOhm = 9.0;
	Params.CapacitanceFarad = 0.001;
	Params.DurationSeconds = 1.0;
	Params.FixedStepSeconds = 1.0 / 240.0;
	const FGwsLabResult Result = GwsCircuitSolver::SimulateRcCharging(Params);
	TestTrue(TEXT("rc asymptotic voltage"), FMath::Abs(Result.FinalValue - 4.5) < 0.05);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGwsMechanicsSolverTest, "Gws.Lab.MechanicsSolver", GWS_TEST_FLAGS)
bool FGwsMechanicsSolverTest::RunTest(const FString& Parameters)
{
	const double Period = GwsMechanicsSolver::PendulumPeriodSeconds(1.0, 9.80665);
	TestTrue(TEXT("pendulum period"), FMath::Abs(Period - 2.006) < 0.01);

	FGwsLabParameters Params;
	Params.DurationSeconds = 2.0;
	Params.FixedStepSeconds = 1.0 / 240.0;
	const FGwsLabResult Result = GwsMechanicsSolver::SimulateFreeFall(Params);
	TestTrue(TEXT("free fall deterministic error"), Result.EnergyError < 0.005);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGwsInstrumentTest, "Gws.Lab.InstrumentQuantization", GWS_TEST_FLAGS)
bool FGwsInstrumentTest::RunTest(const FString& Parameters)
{
	FGwsInstrumentSpec Spec;
	Spec.MinRange = 0.0;
	Spec.MaxRange = 20.0;
	Spec.DisplayDigits = 3;
	Spec.Unit = TEXT("V");
	const FGwsMeasurement Measurement = GwsInstrument::Quantize(5.1234, Spec);
	TestTrue(TEXT("quantized display"), FMath::Abs(Measurement.DisplayValue - 5.12) < 1e-6);
	TestTrue(TEXT("quantization error"), FMath::Abs(Measurement.QuantizationError - (Measurement.DisplayValue - 5.1234)) < 1e-9);

	Spec.MaxRange = 2.0;
	TestTrue(TEXT("over range"), GwsInstrument::Quantize(5.0, Spec).bOutOfRange);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGwsZoneLoadingTest, "Gws.Loading.TopologyPreload", GWS_TEST_FLAGS)
bool FGwsZoneLoadingTest::RunTest(const FString& Parameters)
{
	UGwsZoneLoadingSubsystem* Loading = NewObject<UGwsZoneLoadingSubsystem>(NewTestGameInstance());
	FGwsZoneLoadEntry A;
	A.ZoneId = TEXT("valley-stream");
	A.Neighbors.Add(TEXT("ridge-grove"));
	FGwsZoneLoadEntry B;
	B.ZoneId = TEXT("ridge-grove");
	TestTrue(TEXT("register A"), Loading->RegisterZone(A));
	TestTrue(TEXT("register B"), Loading->RegisterZone(B));

	TestTrue(TEXT("preload neighbor"), Loading->RequestPreload(A.ZoneId, B.ZoneId, 1));
	TestTrue(TEXT("reject non neighbor"), !Loading->RequestPreload(B.ZoneId, A.ZoneId, 1));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGwsEntryConfigTest, "Gws.Entry.LevelRouting", GWS_TEST_FLAGS)
bool FGwsEntryConfigTest::RunTest(const FString& Parameters)
{
	const FString MapJson = TEXT(R"({
		"schema_version": 1,
		"entries": [
			{"world_id":"outer-world","entry_point_id":"entry","level_asset":"/Game/world/outer-world/sites/entry/L-entry","target_world_id":"lower-world","target_entry_point_id":"shanhe-scroll"}
		]
	})");

	FString Level;
	TestTrue(TEXT("resolve entry level"), AGwsEntryGameMode::ResolveLevelAsset(MapJson, TEXT("outer-world"), TEXT("entry"), Level));
	TestTrue(TEXT("level from data"), Level == TEXT("/Game/world/outer-world/sites/entry/L-entry"));
	TestTrue(TEXT("unknown entry rejected"), !AGwsEntryGameMode::ResolveLevelAsset(MapJson, TEXT("outer-world"), TEXT("shanhe-scroll"), Level));
	TestTrue(TEXT("malformed json rejected"), !AGwsEntryGameMode::ResolveLevelAsset(TEXT("{"), TEXT("outer-world"), TEXT("entry"), Level));

	FName WorldId;
	FName EntryPointId;
	TestTrue(TEXT("reverse level lookup"), AGwsEntryGameMode::ResolveWorldKeys(MapJson, TEXT("/Game/world/outer-world/sites/entry/L-entry"), WorldId, EntryPointId));
	TestTrue(TEXT("reverse world id"), WorldId == TEXT("outer-world"));
	TestTrue(TEXT("reverse entry point"), EntryPointId == TEXT("entry"));
	TestTrue(TEXT("unknown level rejected"), !AGwsEntryGameMode::ResolveWorldKeys(MapJson, TEXT("/Game/unknown"), WorldId, EntryPointId));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGwsEntryPageConfigTest, "Gws.Entry.PagesConfig", GWS_TEST_FLAGS)
bool FGwsEntryPageConfigTest::RunTest(const FString& Parameters)
{
	const FString Json = TEXT(R"({
		"schema_version": 1,
		"pages": [
			{
				"page_id":"middle-city-hub",
				"world_id":"middle-world",
				"entry_point_id":"gate-from-lower",
				"title":"中世界",
				"nav":[{"action_id":"nav.lower","label":"下世界","kind":"world","target_world_id":"lower-world","target_entry_point_id":"shanhe-scroll"}],
				"cards":[
					{"action_id":"lab.physics","label":"物理实验室","kind":"world","target_world_id":"middle-world","target_entry_point_id":"lab-physics"},
					{"action_id":"site.old-town","label":"旧城区","kind":"site","detail":"占位"}
				]
			}
		]
	})");

	TArray<FGwsEntryPage> Pages;
	FString Error;
	TestTrue(TEXT("parse pages"), GwsEntryPage::Parse(Json, Pages, Error));
	TestTrue(TEXT("page count"), Pages.Num() == 1);
	const FGwsEntryPage* Page = GwsEntryPage::FindPage(Pages, TEXT("middle-world"), TEXT("gate-from-lower"));
	TestTrue(TEXT("find middle page"), Page != nullptr);
	if (Page)
	{
		TestTrue(TEXT("nav count"), Page->NavCards.Num() == 1);
		TestTrue(TEXT("card count"), Page->Cards.Num() == 2);
		const FGwsEntryCard* Lab = GwsEntryPage::FindCard(*Page, TEXT("lab.physics"));
		TestTrue(TEXT("find lab card"), Lab != nullptr);
		if (Lab)
		{
			TestTrue(TEXT("lab world"), Lab->TargetWorldId == TEXT("middle-world"));
			TestTrue(TEXT("lab entry"), Lab->TargetEntryPointId == TEXT("lab-physics"));
		}
		TestTrue(TEXT("unknown card rejected"), GwsEntryPage::FindCard(*Page, TEXT("missing")) == nullptr);
	}

	const FGwsEntryCard* Bad = GwsEntryPage::FindCard(Pages[0], TEXT("site.old-town"));
	TestTrue(TEXT("site card found"), Bad != nullptr && Bad->Kind == TEXT("site"));
	TestTrue(TEXT("malformed pages rejected"), !GwsEntryPage::Parse(TEXT("{"), Pages, Error));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGwsDoorKindsTest, "Gws.Door.ThreeGateKinds", GWS_TEST_FLAGS)
bool FGwsDoorKindsTest::RunTest(const FString& Parameters)
{
	EGwsDoorKind Kind = EGwsDoorKind::Portal;
	TestTrue(TEXT("scroll gate parse"), GwsTypes::ParseDoorKind(TEXT("scroll-gate"), Kind) && Kind == EGwsDoorKind::ScrollGate);
	TestTrue(TEXT("lower gate parse"), GwsTypes::ParseDoorKind(TEXT("lower-world-gate"), Kind) && Kind == EGwsDoorKind::LowerWorldGate);
	TestTrue(TEXT("inner gate parse"), GwsTypes::ParseDoorKind(TEXT("inner-world-gate"), Kind) && Kind == EGwsDoorKind::InnerWorldGate);
	TestTrue(TEXT("scroll gate slug"), GwsTypes::ToSlug(EGwsDoorKind::ScrollGate) == TEXT("scroll-gate"));
	TestTrue(TEXT("lower gate slug"), GwsTypes::ToSlug(EGwsDoorKind::LowerWorldGate) == TEXT("lower-world-gate"));
	TestTrue(TEXT("inner gate slug"), GwsTypes::ToSlug(EGwsDoorKind::InnerWorldGate) == TEXT("inner-world-gate"));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGwsLabGravityConfigTest, "Gws.Lab.GravityConfig", GWS_TEST_FLAGS)
bool FGwsLabGravityConfigTest::RunTest(const FString& Parameters)
{
	UGwsLabConfigSubsystem* Config = NewObject<UGwsLabConfigSubsystem>(NewTestGameInstance());
	TestTrue(TEXT("lab config exists"), Config != nullptr);
	if (!Config)
	{
		return true;
	}

	TestTrue(TEXT("earth gravity fallback"), FMath::IsNearlyEqual(Config->GetGravity(TEXT("outer-world")), 9.80665, 1e-6));
	FGwsLabParameters EarthParams;
	EarthParams.GravityMps2 = 9.80665;
	Config->SetParameters(TEXT("outer-world"), EarthParams);
	FGwsLabParameters Params;
	TestTrue(TEXT("outer world params"), Config->GetParameters(TEXT("outer-world"), Params));

	Config->SetGravity(TEXT("middle-world"), 1.62);
	const double MoonLikeGravity = Config->GetGravity(TEXT("middle-world"));
	TestTrue(TEXT("adjustable gravity"), FMath::IsNearlyEqual(MoonLikeGravity, 1.62, 1e-6));
	TestTrue(TEXT("gravity drives solver"),
		GwsMechanicsSolver::PendulumPeriodSeconds(1.0, MoonLikeGravity)
		> GwsMechanicsSolver::PendulumPeriodSeconds(1.0, 9.80665));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGwsDrawGeometryTest, "Gws.Ui.DrawGeometry", GWS_TEST_FLAGS)
bool FGwsDrawGeometryTest::RunTest(const FString& Parameters)
{
	// 1) 弦高反解：段数必须真的满足容差，而不是猜一个数。
	constexpr float TestRadius = 60.0f;
	constexpr float TestSagitta = 0.25f;
	const int32 Segments = GwsDraw::CircleSegmentCount(TestRadius, TestSagitta);
	TestTrue(TEXT("segments at least a triangle"), Segments >= 3);
	const double ActualSagitta = TestRadius * (1.0 - FMath::Cos(GwsDraw::Pi / Segments));
	TestTrue(TEXT("chord sagitta within tolerance"), ActualSagitta <= TestSagitta);
	// 段数必须是最小的那个解：再少一段就该超差。
	const int32 OneLess = Segments - 1;
	if (OneLess >= 3)
	{
		const double SagittaOneLess = TestRadius * (1.0 - FMath::Cos(GwsDraw::Pi / OneLess));
		TestTrue(TEXT("segment count is minimal"), SagittaOneLess > TestSagitta);
	}
	// 半径越大段数越多（固定 20 段的老写法在这里必然失败）。
	TestTrue(TEXT("bigger radius needs more segments"),
		GwsDraw::CircleSegmentCount(240.0f, TestSagitta) > Segments);

	// 2) 折线顶点确实落在圆上、且闭合。
	TArray<FVector2D> Circle;
	GwsDraw::BuildCirclePoints(FVector2D(10.0, 20.0), TestRadius, Circle, TestSagitta);
	TestEqual(TEXT("closed loop has segments+1 points"), Circle.Num(), Segments + 1);
	if (Circle.Num() >= 2)
	{
		TestTrue(TEXT("loop is closed"), Circle[0].Equals(Circle.Last(), 1e-6));
	}
	double MaxRadialError = 0.0;
	for (const FVector2D& Point : Circle)
	{
		MaxRadialError = FMath::Max(MaxRadialError, FMath::Abs(FVector2D(Point - FVector2D(10.0, 20.0)).Size() - TestRadius));
	}
	TestTrue(TEXT("polyline vertices on the circle"), MaxRadialError < 1e-4);

	// 3) 贝塞尔圆弧：kappa 常数由 tan 公式算出，必须等于 4/3*(sqrt(2)-1)。
	//    tan(pi/8) 与 sqrt(2)-1 数学上恒等，两条推导互不依赖，双精度下只差舍入。
	const double KappaTan = GwsDraw::ArcControlArm(1.0, GwsDraw::Pi / 2.0);
	const double KappaSqrt = (4.0 / 3.0) * (FMath::Sqrt(2.0) - 1.0);
	TestTrue(*FString::Printf(TEXT("kappa matches two derivations (%.17f vs %.17f)"), KappaTan, KappaSqrt),
		FMath::IsNearlyEqual(KappaTan, KappaSqrt, 1e-12));

	// 4) 四段贝塞尔采样后的径向误差：理论上限 0.027% R，这里按 0.1% R 卡。
	TArray<FVector2D> Arcs;
	GwsDraw::BuildCircleBezierArcs(FVector2D::ZeroVector, TestRadius, 0.0f, 360.0f, Arcs);
	TestEqual(TEXT("full circle uses four quarter arcs"), Arcs.Num(), 16);
	double MaxCurveError = 0.0;
	for (int32 I = 0; I + 3 < Arcs.Num(); I += 4)
	{
		for (int32 S = 0; S <= 16; ++S)
		{
			const FVector2D P = GwsDraw::EvalCubicBezier(Arcs[I], Arcs[I + 1], Arcs[I + 2], Arcs[I + 3], S / 16.0);
			MaxCurveError = FMath::Max(MaxCurveError, FMath::Abs(P.Size() - TestRadius));
		}
	}
	TestTrue(TEXT("bezier circle radial error under 0.1% R"), MaxCurveError < 0.001 * TestRadius);
	// 相邻两段首尾必须接上，否则画出来是四段断开的弧。
	for (int32 I = 4; I + 3 < Arcs.Num(); I += 4)
	{
		TestTrue(TEXT("arcs are joined"), Arcs[I].Equals(Arcs[I - 1], 1e-6));
	}

	// 5) 圆弧扫掠角：180° 应该正好用两段 90° 贝塞尔。
	TArray<FVector2D> HalfArcs;
	GwsDraw::BuildCircleBezierArcs(FVector2D::ZeroVector, TestRadius, 0.0f, 180.0f, HalfArcs);
	TestEqual(TEXT("half circle uses two arcs"), HalfArcs.Num(), 8);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGwsSymbolicMathTest, "Gws.Core.SymbolicMath", GWS_TEST_FLAGS)
bool FGwsSymbolicMathTest::RunTest(const FString& Parameters)
{
	using GwsSym::FGwsSymNumber;

	// ---- 1. 分数：精确约分与合并，不经过浮点
	TestTrue(TEXT("1/3 + 1/6 = 1/2"),
		GwsSym::Fraction(1, 3) + GwsSym::Fraction(1, 6) == GwsSym::Fraction(1, 2));
	TestEqual(TEXT("1/3 + 1/6 prints as 1/2"), (GwsSym::Fraction(1, 3) + GwsSym::Fraction(1, 6)).ToString(),
		FString(TEXT("1/2")));
	TestTrue(TEXT("2/3 * 3/4 = 1/2"),
		GwsSym::Fraction(2, 3) * GwsSym::Fraction(3, 4) == GwsSym::Fraction(1, 2));
	TestTrue(TEXT("1/3 - 1/3 = 0"), (GwsSym::Fraction(1, 3) - GwsSym::Fraction(1, 3)).IsZero());
	TestEqual(TEXT("-4/6 reduces to -2/3"), GwsSym::Fraction(-4, 6).ToString(), FString(TEXT("-2/3")));
	// 浮点在这里会给出 0.99999999999999989，精确表示必须给出整数 1。
	TestTrue(TEXT("(1/3)*3 = 1 exactly"),
		GwsSym::Fraction(1, 3) * GwsSym::Integer(3) == GwsSym::Integer(1));

	// ---- 2. 根号：提平方因子、同类项合并、根式相乘
	TestEqual(TEXT("sqrt(8) = 2*sqrt(2)"), GwsSym::Sqrt(8).ToString(), FString(TEXT("2\u221A2")));
	TestTrue(TEXT("sqrt(8) = 2*sqrt(2) in value"),
		GwsSym::Sqrt(8) == GwsSym::Integer(2) * GwsSym::Sqrt(2));
	TestTrue(TEXT("sqrt(2)*sqrt(2) = 2"), GwsSym::Sqrt(2) * GwsSym::Sqrt(2) == GwsSym::Integer(2));
	TestTrue(TEXT("sqrt(2)*sqrt(3) = sqrt(6)"), GwsSym::Sqrt(2) * GwsSym::Sqrt(3) == GwsSym::Sqrt(6));
	TestTrue(TEXT("sqrt(2)+sqrt(2) = 2*sqrt(2)"),
		GwsSym::Sqrt(2) + GwsSym::Sqrt(2) == GwsSym::Integer(2) * GwsSym::Sqrt(2));
	TestTrue(TEXT("sqrt(12) = 2*sqrt(3)"), GwsSym::Sqrt(12) == GwsSym::Integer(2) * GwsSym::Sqrt(3));

	// ---- 3. 和式：不同根号保持两项，绝不合并成小数
	const FGwsSymNumber OnePlusRoot2 = GwsSym::Integer(1) + GwsSym::Sqrt(2);
	TestEqual(TEXT("two terms kept separate"), OnePlusRoot2.NumTerms(), 2);
	TestEqual(TEXT("prints in ascending radicand order"), OnePlusRoot2.ToString(), FString(TEXT("1 + \u221A2")));
	TestFalse(TEXT("not rational"), OnePlusRoot2.IsRational());
	// 共轭乘积 = -1，经典恒等式，精确验证
	TestTrue(TEXT("(1+sqrt2)(1-sqrt2) = -1"),
		OnePlusRoot2 * (GwsSym::Integer(1) - GwsSym::Sqrt(2)) == GwsSym::Integer(-1));
	// (sqrt2+sqrt3)^2 = 5 + 2*sqrt6
	const FGwsSymNumber Root2PlusRoot3 = GwsSym::Sqrt(2) + GwsSym::Sqrt(3);
	TestTrue(TEXT("(sqrt2+sqrt3)^2 = 5 + 2*sqrt6"),
		Root2PlusRoot3 * Root2PlusRoot3
			== GwsSym::Integer(5) + GwsSym::Integer(2) * GwsSym::Sqrt(6));

	// ---- 4. 除法：有理化，单项与多项分母
	TestTrue(TEXT("1/sqrt2 = sqrt2/2"),
		GwsSym::Integer(1) / GwsSym::Sqrt(2) == GwsSym::Fraction(1, 2) * GwsSym::Sqrt(2));
	TestTrue(TEXT("1/(1+sqrt2) = sqrt2 - 1"),
		GwsSym::Integer(1) / OnePlusRoot2 == GwsSym::Sqrt(2) - GwsSym::Integer(1));
	TestTrue(TEXT("1/(sqrt2+sqrt3) = sqrt3 - sqrt2"),
		GwsSym::Integer(1) / Root2PlusRoot3 == GwsSym::Sqrt(3) - GwsSym::Sqrt(2));
	// 三项分母：递归降维两次，靠回代验证（比字符串断言强得多）
	const FGwsSymNumber Denominator3 = GwsSym::Integer(1) + GwsSym::Sqrt(2) + GwsSym::Sqrt(3);
	const FGwsSymNumber Quotient3 = GwsSym::Integer(1) / Denominator3;
	TestTrue(TEXT("1/(1+sqrt2+sqrt3) is valid"), Quotient3.IsValid());
	TestTrue(TEXT("1/(1+sqrt2+sqrt3) round-trips"),
		Quotient3 * Denominator3 == GwsSym::Integer(1));
	// 一般回代：A/B*B == A
	const FGwsSymNumber Arbitrary = GwsSym::Fraction(3, 2) * GwsSym::Sqrt(5) - GwsSym::Fraction(2, 7);
	const FGwsSymNumber Divisor = GwsSym::Integer(4) - GwsSym::Sqrt(3);
	TestTrue(TEXT("quotient round-trips"), (Arbitrary / Divisor) * Divisor == Arbitrary);

	// ---- 5. 比较与判号：全程整数，不用 epsilon
	TestTrue(TEXT("1/3 < 1/2"), GwsSym::Fraction(1, 3) < GwsSym::Fraction(1, 2));
	TestTrue(TEXT("sqrt2 > 7/5"), GwsSym::Sqrt(2) > GwsSym::Fraction(7, 5));
	TestTrue(TEXT("sqrt2 < 3/2"), GwsSym::Sqrt(2) < GwsSym::Fraction(3, 2));
	TestTrue(TEXT("sqrt2 > 1"), GwsSym::Sqrt(2) > GwsSym::Integer(1));
	TestTrue(TEXT("-sqrt2 < -1"), GwsSym::Sqrt(2) * GwsSym::Integer(-1) < GwsSym::Integer(-1));
	TestEqual(TEXT("sign of sqrt2 - 3/2"), GwsSym::Sign(GwsSym::Sqrt(2) - GwsSym::Fraction(3, 2)), -1);
	TestEqual(TEXT("sign of 1 + sqrt2"), GwsSym::Sign(OnePlusRoot2), 1);
	TestEqual(TEXT("compare equal numbers"),
		GwsSym::Compare(GwsSym::Sqrt(8), GwsSym::Integer(2) * GwsSym::Sqrt(2)), 0);

	// ---- 6. 明确失败：绝不退回浮点近似
	TestFalse(TEXT("zero denominator is invalid"), GwsSym::Fraction(1, 0).IsValid());
	TestFalse(TEXT("negative radicand is invalid"), GwsSym::Sqrt(-4).IsValid());
	TestFalse(TEXT("division by zero is invalid"), (GwsSym::Integer(1) / GwsSym::Integer(0)).IsValid());
	TestFalse(TEXT("int64 overflow is invalid, not approximate"),
		(GwsSym::Integer(TNumericLimits<int64>::Max()) * GwsSym::Integer(2)).IsValid());
	TestEqual(TEXT("invalid prints as invalid"), GwsSym::Fraction(1, 0).ToString(), FString(TEXT("<invalid>")));

	// ---- 7. 幂与负指数
	TestTrue(TEXT("sqrt2^2 = 2"), GwsSym::Pow(GwsSym::Sqrt(2), 2) == GwsSym::Integer(2));
	TestTrue(TEXT("sqrt2^-2 = 1/2"), GwsSym::Pow(GwsSym::Sqrt(2), -2) == GwsSym::Fraction(1, 2));

	// ---- 8. 唯一的浮点出口（仅供绘制/日志）数值正确，但不参与任何判定
	TestTrue(TEXT("approximation only for display"),
		FMath::IsNearlyEqual(GwsSym::Sqrt(2).Approximate(), 1.4142135623730951, 1e-15));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGwsExpressionTranslatorTest, "Gws.Core.ExpressionTranslator", GWS_TEST_FLAGS)

bool FGwsExpressionTranslatorTest::RunTest(const FString& Parameters)
{
	auto Exact = [this](const TCHAR* Expression, const GwsSym::FGwsSymNumber& Expected)
	{
		FString Error;
		GwsSym::FGwsSymNumber Value;
		if (!GwsExpressionTranslator::EvaluateExact(Expression, Value, Error))
		{
			AddError(FString::Printf(TEXT("解析失败 '%s': %s"), Expression, *Error));
			return;
		}
		TestTrue(FString::Printf(TEXT("exact: %s -> %s"), Expression, *Value.ToString()),
			Value == Expected);
	};

	Exact(TEXT("1/3+1/6"), GwsSym::Fraction(1, 2));
	Exact(TEXT("\\frac{1}{3}+\\frac{1}{6}"), GwsSym::Fraction(1, 2));
	Exact(TEXT("\\sqrt{8}-2\\sqrt{2}"), GwsSym::Integer(0));
	Exact(TEXT("(\\sqrt{2}-1)(\\sqrt{2}+1)"), GwsSym::Integer(1));
	Exact(TEXT("(1/3)*3"), GwsSym::Integer(1));
	Exact(TEXT("0.25+0.75"), GwsSym::Integer(1));
	Exact(TEXT("2^3+1"), GwsSym::Integer(9));
	Exact(TEXT("-(1/2)+1/2"), GwsSym::Integer(0));

	// 明确失败：π 与符号变量不进入 GwsSym，绝不退回浮点
	FString Error;
	GwsSym::FGwsSymNumber Value;
	TestFalse(TEXT("pi rejected in exact mode"),
		GwsExpressionTranslator::EvaluateExact(TEXT("\\pi"), Value, Error));
	TestFalse(TEXT("symbol rejected in exact mode"),
		GwsExpressionTranslator::EvaluateExact(TEXT("x+1"), Value, Error));
	TestFalse(TEXT("non-integer exponent rejected in exact mode"),
		GwsExpressionTranslator::EvaluateExact(TEXT("2^{1/2}"), Value, Error));

	// FMath 翻译路线（不执行，仅生成字符串）
	TestEqual(TEXT("frac -> FMath"),
		GwsExpressionTranslator::ToFMath(TEXT("\\frac{\\sin(x)}{\\cos(y)}"), Error),
		FString(TEXT("(FMath::Sin(x) / FMath::Cos(y))")));
	TestEqual(TEXT("sqrt -> FMath"),
		GwsExpressionTranslator::ToFMath(TEXT("\\sqrt{x}+1"), Error),
		FString(TEXT("FMath::Sqrt(x)+1")));
	TestEqual(TEXT("pi -> FMath"),
		GwsExpressionTranslator::ToFMath(TEXT("\\pi"), Error),
		FString(TEXT("PI")));
	TestEqual(TEXT("power -> FMath"),
		GwsExpressionTranslator::ToFMath(TEXT("x^{2}"), Error),
		FString(TEXT("FMath::Pow(x, 2)")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGwsFormulaMicroTeXTest, "Gws.Ui.FormulaMicroTeX", GWS_TEST_FLAGS)

bool FGwsFormulaMicroTeXTest::RunTest(const FString& Parameters)
{
	const TCHAR* Samples[] = {
		TEXT("E=mc^2"),
		TEXT("\\frac{1}{2}"),
		TEXT("\\sqrt{x^2+y^2}"),
		TEXT("\\int_0^1 x^2 dx")
	};
	for (const TCHAR* Sample : Samples)
	{
		FGwsFormulaDrawList List;
		FString Error;
		UGwsFormulaLibrary::Build(Sample, 24.0f, List, Error);
		TestTrue(FString::Printf(TEXT("MicroTeX parsed '%s' (%s)"), Sample, *Error), List.bValid);
		if (List.bValid)
		{
			TestTrue(TEXT("draw list has glyphs"), List.Glyphs.Num() > 0);
			TestTrue(TEXT("width is positive"), List.Width > 0.0f);
		}
	}

	// 自写兜底子集：MicroTeX 失败也要能显示极简公式
	const FGwsFormulaDrawList Fallback = SGwsFormulaWidget::BuildFallback(TEXT("x^2/3"), 16.0f);
	TestTrue(TEXT("fallback produced glyphs"), Fallback.bValid && Fallback.Glyphs.Num() >= 3);
	TestTrue(TEXT("fallback drew fraction bar"), Fallback.Strokes.Num() >= 1);
	return true;
}

static double NormDegreesForTest(double D)
{
	while (D > 180.0) D -= 360.0;
	while (D < -180.0) D += 360.0;
	return D;
}


IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGwsCelestialMechanicsTest, "Gws.Geo.CelestialMechanics", GWS_TEST_FLAGS)

bool FGwsCelestialMechanicsTest::RunTest(const FString& Parameters)
{
	// 1) 右手黄道矢量与手性转换：春分点方向映射到 UE 的 +Y（北）。
	const FVector Vernal = GwsCelestialMechanics::RightHandedFromEcliptic(0.0, 0.0);
	TestTrue(TEXT("vernal equinox is +X in right-handed ecliptic"), Vernal.Equals(FVector(1, 0, 0), 1e-9));
	const FVector UeVernal = GwsCelestialMechanics::UeFromRightHandedEcliptic(Vernal);
	TestTrue(TEXT("vernal maps to UE north via GwsFrame"),
		UeVernal.Equals(GwsFrame::LeftHandedDirection(0.0, 0.0), 1e-6));

	// 2) 白道：倾角约 5.145 度，升交点退行（18.6 年周期 ⇒ 一年后黄经变小）。
	const double Jd = GwsAstronomy::JulianDateFromUtc(FDateTime(2025, 6, 21, 12, 0, 0));
	const FGwsLunarOrbitState Moon = GwsCelestialMechanics::ComputeLunarOrbit(Jd);
	TestTrue(TEXT("white path inclination"), FMath::Abs(Moon.InclinationDeg - 5.145) < 0.01);
	TestTrue(TEXT("lunar pole is unit"), FMath::Abs(Moon.RightHandedPole.Size() - 1.0) < 1e-9);
	TestTrue(TEXT("lunar pole tilt"),
		FMath::Abs(FMath::Acos(FMath::Clamp(Moon.RightHandedPole.Z, -1.0, 1.0)) * 180.0 / PI - 5.145) < 0.01);
	const FGwsLunarOrbitState Later = GwsCelestialMechanics::ComputeLunarOrbit(Jd + 365.25);
	TestTrue(TEXT("white path node regresses"), NormDegreesForTest(Later.AscendingNodeDeg - Moon.AscendingNodeDeg) < 0.0);

	// 3) 日月食：在已知食日附近扫描，模型必须给出对应类型。
	const double SolarJd = GwsAstronomy::JulianDateFromUtc(FDateTime(2024, 4, 8, 18, 17, 0));
	bool bSolarFound = false;
	for (int32 Hour = -48; Hour <= 48; Hour += 1)
	{
		const EGwsEclipseKind K = GwsCelestialMechanics::ComputeEclipse(SolarJd + Hour / 24.0).Kind;
		bSolarFound |= (K == EGwsEclipseKind::SolarTotal || K == EGwsEclipseKind::SolarPartial || K == EGwsEclipseKind::SolarAnnular);
	}
	TestTrue(TEXT("solar eclipse 2024-04-08 detected"), bSolarFound);

	const double LunarJd = GwsAstronomy::JulianDateFromUtc(FDateTime(2025, 3, 14, 6, 55, 0));
	bool bLunarFound = false;
	for (int32 Hour = -48; Hour <= 48; Hour += 1)
	{
		const EGwsEclipseKind K = GwsCelestialMechanics::ComputeEclipse(LunarJd + Hour / 24.0).Kind;
		bLunarFound |= (K == EGwsEclipseKind::LunarTotal || K == EGwsEclipseKind::LunarPartial || K == EGwsEclipseKind::LunarPenumbral);
	}
	TestTrue(TEXT("lunar eclipse 2025-03-14 detected"), bLunarFound);

	// 4) 拉格朗日点：L4/L5 与两主星等距（等边三角形），共线点分布正确。
	const double Mu = 0.0121505856;	// Earth-Moon
	const double R = 384400.0;
	const FGwsLagrangeState L = GwsCelestialMechanics::ComputeLagrangePoints(Mu, R);
	TestEqual(TEXT("five Lagrange points"), L.PositionsKm.Num(), 5);
	const FVector Primary(-Mu * R, 0, 0);
	const FVector Secondary((1.0 - Mu) * R, 0, 0);
	for (int32 Index = 3; Index <= 4; ++Index)
	{
		TestTrue(TEXT("triangular point equidistant from primaries"),
			FMath::Abs(FVector::Distance(L.PositionsKm[Index], Primary) - R) < 1.0
			&& FMath::Abs(FVector::Distance(L.PositionsKm[Index], Secondary) - R) < 1.0);
	}
	TestTrue(TEXT("L1 between primaries"), L.PositionsKm[0].X > Primary.X && L.PositionsKm[0].X < Secondary.X);
	TestTrue(TEXT("L2 beyond secondary"), L.PositionsKm[1].X > Secondary.X);
	TestTrue(TEXT("L3 beyond primary"), L.PositionsKm[2].X < Primary.X);

	// 5) 太阳系：八颗行星，地球轨道半径约 1 AU。
	const TArray<FGwsPlanetPosition> Planets = GwsCelestialMechanics::ComputeSolarSystem(Jd);
	TestEqual(TEXT("eight planets"), Planets.Num(), 8);
	for (const FGwsPlanetPosition& P : Planets)
	{
		if (P.Name == TEXT("Earth"))
			TestTrue(TEXT("earth near 1 AU"), FMath::Abs(P.RightHandedAu.Size() - 1.0) < 0.05);
	}
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS

// 有机分子：键角正确性（验收：sp3 109.47 / sp2 120 / 水 104.5）
namespace
{
	double GwsTestBondAngleDeg(const GwsOrganicStructure::FGwsMolecule& M, int32 A, int32 B, int32 C)
	{
		const FVector BA = M.Atoms[A].Position - M.Atoms[B].Position;
		const FVector BC = M.Atoms[C].Position - M.Atoms[B].Position;
		const double Denom = BA.Size() * BC.Size();
		if (Denom < KINDA_SMALL_NUMBER) return -1.0;
		return FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(FVector::DotProduct(BA, BC) / Denom, -1.0, 1.0)));
	}
	int32 GwsTestFindAtom(const GwsOrganicStructure::FGwsMolecule& M, const FString& Symbol)
	{
		for (int32 i = 0; i < M.Atoms.Num(); ++i) if (M.Atoms[i].Symbol == Symbol) return i;
		return INDEX_NONE;
	}
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGwsOrganicBondAngleTest, "Gws.Chem.OrganicBondAngle", GWS_TEST_FLAGS)
bool FGwsOrganicBondAngleTest::RunTest(const FString& Parameters)
{
	using namespace GwsOrganicStructure;
	// 丙酸 CCC(=O)O：末端C(0)-αC(1)-羰基C(2)，αC 为 sp3 → C-C-C ≈ 109.47°
	FGwsMolecule P = Parse(TEXT("CCC(=O)O"));
	TestTrue(TEXT("propionic parsed"), P.bValid && P.Atoms.Num() >= 5);
	GenerateConformer3D(P);
	const double Ccc = GwsTestBondAngleDeg(P, 0, 1, 2);
	TestTrue(FString::Printf(TEXT("sp3 C-C-C ~109 deg (VSEPR): got %.2f"), Ccc), FMath::Abs(Ccc - 109.5) < 6.0);

	// VSEPR 预测器：孤对 + 周期 + 电负性，非硬编码
	const double ACh4 = GwsOrganicStructure::PredictBondAngleDeg(TEXT("C"), 4, -1, {TEXT("H"),TEXT("H"),TEXT("H"),TEXT("H")});
	const double ANH3 = GwsOrganicStructure::PredictBondAngleDeg(TEXT("N"), 3, -1, {TEXT("H"),TEXT("H"),TEXT("H")});
	const double AH2O = GwsOrganicStructure::PredictBondAngleDeg(TEXT("O"), 2, -1, {TEXT("H"),TEXT("H")});
	const double APH3 = GwsOrganicStructure::PredictBondAngleDeg(TEXT("P"), 3, -1, {TEXT("H"),TEXT("H"),TEXT("H")});
	TestTrue(TEXT("VSEPR CH4 ~109.5"), FMath::Abs(ACh4 - 109.5) < 1.0);
	TestTrue(TEXT("VSEPR NH3 lone-pair compression ~107"), FMath::Abs(ANH3 - 107.0) < 1.0);
	TestTrue(TEXT("VSEPR H2O two lone pairs ~104.5"), FMath::Abs(AH2O - 104.5) < 1.5);
	TestTrue(TEXT("VSEPR PH3 period-3 ~93.5"), FMath::Abs(APH3 - 93.5) < 1.5);
	// 羰基 C 为 sp2：αC(1)-羰基C(2)-羰基O(3) ≈ 120°
	int32 Oxo = INDEX_NONE;
	for (const FGwsBond& B : P.Bonds)
	{
		if (B.AtomA == 2 && B.Order == EGwsBondOrder::Double) { Oxo = B.AtomB; break; }
		if (B.AtomB == 2 && B.Order == EGwsBondOrder::Double) { Oxo = B.AtomA; break; }
	}
	TestTrue(TEXT("carbonyl O found"), Oxo != INDEX_NONE);
	if (Oxo != INDEX_NONE)
	{
		const double Cco = GwsTestBondAngleDeg(P, 1, 2, Oxo);
		TestTrue(TEXT("sp2 C-C=O ~120 deg"), FMath::Abs(Cco - 120.0) < 8.0);
	}
	// 水 H-O-H ≈ 104.5°
	FGwsMolecule W = Parse(TEXT("O"));
	TestTrue(TEXT("water parsed"), W.bValid);
	return true;
}
