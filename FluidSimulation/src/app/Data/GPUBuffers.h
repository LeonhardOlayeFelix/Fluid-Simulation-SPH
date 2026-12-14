#pragma once

enum SSBOBinding : unsigned int {
	Positions = 0,
	PredictedPositions = 1,
	Velocities = 2,
	PredictedVelocities = 3,
	Accelerations = 4,
	PressureForceDensities = 5,
	ViscousForceDensities = 6,
	SurfaceTensionForceDensities = 7,
	ColorFieldGradients = 8,
	ResultantForceDensities = 9,
	Densities = 10,
	Pressures = 11,
	BoundaryPositions = 12,
	Statistics = 13,
	FluidCellCounts = 18,
	FluidCellKeys = 19,
	FluidCellSlots = 20,
	FluidCellStart = 21,
	FluidCellBlockSums = 22,
	FluidCellSorted = 23,
	BoundaryCellCounts = 24,
	BoundaryCellKeys = 25,
	BoundaryCellSlots = 26,
	BoundaryCellStart = 27,
	BoundaryCellBlockSums = 28,
	BoundaryCellSorted = 29,
};

struct GPUSSBOIDs {
	unsigned int PositionsID{};
	unsigned int PredictedPositionsID{};
	unsigned int VelocitiesID{};
	unsigned int PredictedVelocitiesID{};
	unsigned int AccelerationsID{};
	unsigned int PressureForceDensitiesID{};
	unsigned int ViscousForceDensitiesID{};
	unsigned int SurfaceTensionForceDensitiesID{};
	unsigned int ColorFieldGradientsID{};
	unsigned int ResultantForceDensitiesID{};
	unsigned int DensitiesID{};
	unsigned int PressuresID{};
	unsigned int BoundaryPositionsID{};
	unsigned int StatisticsID{};

	unsigned int FluidCellCountsID{};
	unsigned int FluidCellKeysID{};
	unsigned int FluidCellSlotsID{};
	unsigned int FluidCellStartID{};
	unsigned int FluidCellBlockSumsID{};
	unsigned int FluidCellSortedID{};
};