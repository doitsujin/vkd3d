struct VsOut
{
    float4 position : SV_POSITION;
    float4 color : COLOR;
};

cbuffer args_t : register(b0)
{
    float4 color;
};  

VsOut main(float4 position : POSITION)
{
    VsOut result;
    result.position = position;
    result.color = color;
    return result;
}
