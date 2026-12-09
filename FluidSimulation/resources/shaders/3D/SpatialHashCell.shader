uint hashCell(int x, int y, int z, uint n)
{
	uint p1 = 73856093u;
	uint p2 = 19349663u;
	uint p3 = 83492791u;

	uint key = (uint(x) * p1) ^ (uint(y) * p2) ^ (uint(z) * p3);

	return key % n;
}
