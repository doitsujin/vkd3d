struct PsInput
{
    float4 position : SV_POSITION;
    float4 c0 : COLOR0;
    float4 c1 : COLOR1;
};

struct PsOutput
{
    float4 c0 : SV_TARGET0;
    float4 c1 : SV_TARGET1;
};

PsOutput main(in PsInput ps_in)
{
    PsOutput result;
    result.c0 = ps_in.c0;
    result.c1 = ps_in.c1;
    return result;
}
