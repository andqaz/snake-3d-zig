// Смешивание сока с материалом поля до наложения контактных теней Rain.hlsl.
// Карта привязана к миру. Воду определяем по шероховатости той же лужи, что даёт отражение.
float2 uv = PositionWS.xy / 750.0 + 0.5;
float rough = Finish.z;
if (Active < .5 || any(abs(uv - .5) >= .5) || abs(PositionWS.z) > 3.)
    return float4(GroundTint, rough);
float pool = Water * (1. - smoothstep(.055, .225, rough));
float2 distortion = Finish.xy * (.002 + .011 * pool);
float4 dye = Texture2DSampleLevel(Field, FieldSampler, uv + distortion, 0);
float density = dye.a * (1. - smoothstep(.5, 3., abs(PositionWS.z)));
float3 pigment = lerp(dye.rgb, dot(dye.rgb, float3(.21,.72,.07)).xxx, .39 * pool);
float3 stained = pigment * (.42 + .52 * Grain + .38 * GroundTint);
float3 color = lerp(GroundTint, stained, saturate(density * (1. - .27 * pool)));
return float4(color, lerp(rough, min(rough, .115), smoothstep(.16, .85, density)));
