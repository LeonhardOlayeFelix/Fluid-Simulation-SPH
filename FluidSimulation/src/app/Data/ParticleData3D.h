#pragma once
#include <glm/glm.hpp>
#include <vector>

struct BoundaryData3D {
	std::vector<glm::vec4> Positions{};

	inline void clear() { Positions.clear(); }
	inline bool empty() const { return size() == 0; }
	inline size_t size() const { return Positions.size(); }
	inline void resize(size_t n) { Positions.resize(n); }
	inline void reserve(size_t n) { Positions.reserve(n); }
};

struct FluidData3D {
	std::vector<glm::vec4> Positions{};

	inline void clear() { Positions.clear(); }
	inline bool empty() const { return size() == 0; }
	inline size_t size() const { return Positions.size(); }
	inline void resize(size_t n) { Positions.resize(n); }
	inline void reserve(size_t n) { Positions.reserve(n); }
};
