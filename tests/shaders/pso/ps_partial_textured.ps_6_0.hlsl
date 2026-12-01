SamplerState s;
Texture2D<float4> t;

float4 main(float4 position : SV_POSITION, float2 coord : TEXCOORD) : SV_TARGET
{
    return t.Sample(s, coord);
}
