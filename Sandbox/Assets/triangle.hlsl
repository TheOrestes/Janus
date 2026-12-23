// Positions come from SV_VertexID, no vertex buffer yet.
// Winding is clockwise on screen (signed area A < 0, y up): front-facing under the D3D12 default.
float4 VSMain(uint id : SV_VertexID) : SV_Position
{
    static const float2 arrPos[3] = { float2(0.0, 0.5), float2(0.5, -0.5), float2(-0.5, -0.5) };
    return float4(arrPos[id], 0.0, 1.0);
}

float4 PSMain() : SV_Target
{
    return float4(1.0, 0.5, 0.0, 1.0);
}