struct VertexInput {
    float3 pos;
    float4 color;
    float2 uv;
};

struct VertexOutput {
    float4 pos : SV_Position;
    float4 color;
    float2 uv;
};

// Binding 1 is the current dispatch's output in both ping-pong sets.
[[vk_binding(1, 0)]]
StructuredBuffer<int8_t> board;

struct DisplayParams {
    float4x4 transform;
    uint2 size;
};

[[vk_push_constant]]
ConstantBuffer<DisplayParams> display;

[shader("vertex")]
VertexOutput vertMain(VertexInput vIn) {
    return VertexOutput(
        mul(display.transform, float4(vIn.pos, 1.f)), vIn.color, vIn.uv
    );
}

[shader("fragment")]
float4 fragMain(VertexOutput fIn) : SV_Target {
    uint2 cell = min(uint2(saturate(fIn.uv) * display.size), display.size - 1);
    float value = board[cell.y * display.size.x + cell.x] > 0 ? 1.f : 0.f;
    return float4(value, value, value, 1.f);
}
