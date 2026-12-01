struct VsOut
{
    float4 position : SV_POSITION;
    float2 coord : TEXCOORD;
};

VsOut main(float4 position : POSITION)
{
    VsOut result;
    result.position = position;
    result.coord = 0.5f + 0.5f * position.xy;
    return result;
}
