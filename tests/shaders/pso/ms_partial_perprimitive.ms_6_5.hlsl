struct MsOutput
{
    float4 position : SV_POSITION;
};

struct MsPrimitive {
    float4 c0 : COLOR0;
    float4 c1 : COLOR1;
};

cbuffer args_t : register(b0)
{
    float4 c0;
    float4 c1;
    float depth;
};

[outputtopology("triangle")]
[numthreads(3, 1, 1)]
void main(in uint tid : SV_GROUPINDEX, out indices uint3 idx[1], out vertices MsOutput vtx[3], out primitives MsPrimitive prim[1])
{
    SetMeshOutputCounts(3, 1);

    float x = -1.0f + 4.0f * float(tid & 1);
    float y =  1.0f - 2.0f * float(tid & 2);

    MsOutput v;
    v.position = float4(x, y, depth, 1.0f);

    MsPrimitive p;
    p.c0 = c0;
    p.c1 = c1;

    vtx[tid] = v;

    if (tid == 0) {
        idx[tid] = uint3(0, 1, 2);
        prim[tid] = p;
    }
}
