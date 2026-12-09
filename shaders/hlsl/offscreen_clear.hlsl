// Первые четыре корневые константы задают цвет этого прохода.
// The first four root constants supply this pass's background color.
cbuffer OffscreenClear : register(b0)
{
    float4 background;
};

float4 psClear() : SV_Target
{
    return background;
}
