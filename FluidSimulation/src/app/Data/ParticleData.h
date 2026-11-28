#pragma once
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <vector>

struct BoundaryArrays {
	std::vector<glm::vec2> Positions{};

	inline void clear() { Positions.clear(); }
	inline bool empty() const { return size() == 0; }
	inline size_t size() const { return Positions.size(); }
	inline void resize(size_t n) { Positions.resize(n); }
	inline void reserve(size_t n) { Positions.reserve(n); }
};
struct FluidArrays {

	std::vector<glm::vec2> Positions{};
	std::vector<glm::vec2> PredictedPositions{};
	std::vector<glm::vec2> Velocities{};
	std::vector<glm::vec2> PredictedVelocities{};
	std::vector<glm::vec2> Accelerations{};
	std::vector<glm::vec2> PressureForceDensities{};
	std::vector<glm::vec2> ViscousForceDensities{};
	std::vector<glm::vec2> SurfaceTensionForceDensities{};
	std::vector<glm::vec2> ColorFieldGradients{};
	std::vector<glm::vec2> ResultantForceDensities{};
	std::vector<float> Densities{};
	std::vector<float> Pressures{};


	inline void resize(size_t n) {
		Positions.resize(n);
		PredictedPositions.resize(n);
		Velocities.resize(n);
		PredictedVelocities.resize(n);
		Accelerations.resize(n);
		PressureForceDensities.resize(n);
		ViscousForceDensities.resize(n);
		SurfaceTensionForceDensities.resize(n);
		ColorFieldGradients.resize(n);
		ResultantForceDensities.resize(n);
		Densities.resize(n);
		Pressures.resize(n);

	}

	inline bool empty() const { return size() == 0; }
	inline size_t size() const { return Positions.size(); }

	inline glm::vec2 RecalculateResultantForceDensity(size_t i)
	{
		ResultantForceDensities[i] = PressureForceDensities[i] + ViscousForceDensities[i] + SurfaceTensionForceDensities[i];
		return ResultantForceDensities[i];

	}

};