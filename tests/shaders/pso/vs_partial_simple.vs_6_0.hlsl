struct PsInput
{
    float4 position : SV_POSITION;
    float4 c0 : COLOR0;
    float4 c1 : COLOR1;
};

cbuffer args_t : register(b0)
{
    float4 c0;
    float4 c1;
    float depth;
};

PsInput main(in uint vid : SV_VERTEXID)
{
    float x = -1.0f + 4.0f * float(vid & 1);
    float y =  1.0f - 2.0f * float(vid & 2);

    PsInput result;
    result.position = float4(x, y, depth, 1.0f);
    result.c0 = c0;
    result.c1 = c1;

    if (vid >= 0xffff)
        result.position.w = 0.0f;

    return result;
}
