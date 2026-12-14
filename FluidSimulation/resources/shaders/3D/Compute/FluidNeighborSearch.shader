void forEachFluidNeighbour(uint i)
{
	float h = u_SmoothingRadius;
	float h2 = h * h;
	uint n = uint(u_FluidParticleCount);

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

				uint cellStart = start[cellKey];
				uint cellEnd = cellStart + count[cellKey];

				for (uint k = cellStart; k < cellEnd; k++)
				{
					uint j = sorted[k];

					vec3 q = predictedPositions[j].xyz;

					if (ivec3(floor(q / h)) != neighbourCell) continue;

					vec3 r = p - q;

					if (dot(r, r) < h2)
						processFluidNeighbour(i, j);
				}
			}
		}
	}
}