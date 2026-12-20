// Fullscreen-triangle vertex shader: positions come from SV_VertexID, no vertex buffer.
float4 VSMain(uint id : SV_VertexID) : SV_Position
{
    float2 p = float2((id << 1) & 2, id & 2);
    return float4(p * 2.0 - 1.0, 0.0, 1.0);
}

float4 PSMain() : SV_Target
{
    return float4(1.0, 0.5, 0.0, 1.0);
}