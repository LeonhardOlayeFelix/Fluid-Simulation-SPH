uint hashCell(int x, int y, uint n)
{
	uint p1 = 73856093u;
	uint p2 = 19349663u;

	uint key = (uint(x) * p1) ^ (uint(y) * p2);

	return key % n;
}