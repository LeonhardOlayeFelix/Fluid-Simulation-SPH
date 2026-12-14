void forEachBoundaryNeighbour(uint i)
{
	float h = u_SmoothingRadius;
	float h2 = h * h;
	uint n = uint(u_BoundaryParticleCount);

	if (n == 0u) return; // no boundary particles

	vec3 p = predictedPositions[i].xyz;

	ivec3 cell = ivec3(floor(p / h));

	for (int xOffset = -1; xOffset <= 1; xOffset++)
	{
		for (int yOffset = -1; yOffset <= 1; yOffset++)
		{
			for (int zOffset = -1; zOffset <= 1; zOffset++)
			{
				ivec3 neighbourCell = cell + ivec3(xOffset, yOffset, zOffset);
				uint cellKey = hashCell(neighbourCell.x, neighbourCell.y, neighbourCell.z, n);

				uint cellStart = boundaryStart[cellKey];
				uint cellEnd = cellStart + boundaryCount[cellKey];

				for (uint k = cellStart; k < cellEnd; k++)
				{
					uint b = boundarySorted[k];

					vec3 q = boundaryPositions[b].xyz;

					if (ivec3(floor(q / h)) != neighbourCell) continue;

					vec3 r = p - q;

					if (dot(r, r) < h2)
						processBoundaryNeighbour(i, b);
				}
			}
		}
	}
}