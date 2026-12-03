#shader compute
#version 450 core

layout (local_size_x = 64, local_size_y = 1, local_size_z = 1) in;

layout(std430, binding = 14) buffer FluidCellEntriesBuffer
{
	uvec2 fluidCellEntries[];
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
            if (fluidCellEntries[i].x > fluidCellEntries[ij].x)
            {
                uvec2 temp = fluidCellEntries[i];
                fluidCellEntries[i] = fluidCellEntries[ij];
                fluidCellEntries[ij] = temp;
            }
        }
        else
        {
            if (fluidCellEntries[i].x < fluidCellEntries[ij].x)
            {
                uvec2 temp = fluidCellEntries[i];
                fluidCellEntries[i] = fluidCellEntries[ij];
                fluidCellEntries[ij] = temp;
            }
        }
    }
}
