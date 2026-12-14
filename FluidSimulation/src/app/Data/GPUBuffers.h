#pragma once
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
	FluidCellEntries = 14,
	FluidCellStarts = 15,
	BoundaryCellEntries = 16,
	BoundaryCellStarts = 17,
	FluidCellCounts = 18,
	FluidCellKeys = 19,
	FluidCellSlots = 20,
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
	unsigned int FluidCellEntriesID{};
	unsigned int FluidCellStartsID{};
	unsigned int BoundaryCellEntriesID{};
	unsigned int BoundaryCellStartsID{};

	unsigned int FluidCellCountsID{};
	unsigned int FluidCellKeysID{};
	unsigned int FluidCellSlotsID{};
};