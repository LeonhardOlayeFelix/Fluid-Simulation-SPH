#shader compute
#version 450 core

layout (local_size_x = 64, local_size_y = 1, local_size_z = 1) in;

layout(std430, binding = 16) buffer BoundaryCellEntriesBuffer
{
	uvec2 boundaryCellEntries[];
};

uniform int u_PaddedCount;
uniform int u_K;
uniform int u_J;

void main() 
{
	uint i = gl_GlobalInvocationID.x;

    if (i >= u_PaddedCount) return;

    uint j = uint(u_J);
    uint k = uint(u_K);

	uint ij = i ^ j;

    if (ij > i)
    {
        if ((i & k) == 0)
        {
            if (boundaryCellEntries[i].x > boundaryCellEntries[ij].x)
            {
                uvec2 temp = boundaryCellEntries[i];
                boundaryCellEntries[i] = boundaryCellEntries[ij];
                boundaryCellEntries[ij] = temp;
            }
        }
        else
        {
            if (boundaryCellEntries[i].x < boundaryCellEntries[ij].x)
            {
                uvec2 temp = boundaryCellEntries[i];
                boundaryCellEntries[i] = boundaryCellEntries[ij];
                boundaryCellEntries[ij] = temp;
            }
        }
    }
}
