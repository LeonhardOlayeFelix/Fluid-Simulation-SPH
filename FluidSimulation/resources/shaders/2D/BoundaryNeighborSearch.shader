void forEachBoundaryNeighbour(uint i)
{
	float h = u_SmoothingRadius;
	float h2 = h * h;
	uint n = uint(u_BoundaryParticleCount);

	int cellX = int(floor(predictedPositions[i].x / h));
	int cellY = int(floor(predictedPositions[i].y / h));

	uint searchedKeys[9];
	int searchedKeyCount = 0;

	for (int rowOffset = -1; rowOffset <= 1; rowOffset++)
	{
		for (int colOffset = -1; colOffset <= 1; colOffset++)
		{
			uint cellKey = hashCell(cellX + rowOffset, cellY + colOffset, n);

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

			uint startParticleIndex = boundaryCellStarts[cellKey];
			if (startParticleIndex == 0xFFFFFFFFu) continue; // empty cell

			for (uint lookUpIndex = startParticleIndex; lookUpIndex < n; lookUpIndex++)
			{
				if (boundaryCellEntries[lookUpIndex].x != cellKey) break;

				uint b = boundaryCellEntries[lookUpIndex].y;

				vec2 r = predictedPositions[i] - boundaryPositions[b];

				if (dot(r, r) < h2)
					processBoundaryNeighbour(i, b);
			}
		}
	}
}