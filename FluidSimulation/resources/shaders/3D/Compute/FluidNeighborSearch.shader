void forEachFluidNeighbour(uint i)
{
	float h = u_SmoothingRadius;
	float h2 = h * h;
	uint n = uint(u_FluidParticleCount);

	vec3 p = predictedPositions[i].xyz;

	int cellX = int(floor(p.x / h));
	int cellY = int(floor(p.y / h));
	int cellZ = int(floor(p.z / h));

	uint searchedKeys[27];
	int searchedKeyCount = 0;

	for (int xOffset = -1; xOffset <= 1; xOffset++)
	{
		for (int yOffset = -1; yOffset <= 1; yOffset++)
		{
			for (int zOffset = -1; zOffset <= 1; zOffset++)
			{
				uint cellKey = hashCell(cellX + xOffset, cellY + yOffset, cellZ + zOffset, n);

				bool alreadySearched = false;
				for (int k = 0; k < searchedKeyCount; k++)
				{
					if (searchedKeys[k] == cellKey)
					{
						alreadySearched = true;
						break;
					}
				}
				if (alreadySearched) continue;

				searchedKeys[searchedKeyCount++] = cellKey;

				uint cellStart = start[cellKey];
				uint cellCount = count[cellKey];

				for (uint k = cellStart; k < cellStart + cellCount; k++)
				{
					uint j = sorted[k];

					vec3 r = p - predictedPositions[j].xyz;

					if (dot(r, r) < h2)
						processFluidNeighbour(i, j);
				}
			}
		}
	}
}
