// Влажный камень. XY — наклон нормали, Z — шероховатость, W — пропускание света мокрой поверхностью.
// Период и точки удара синхронизированы с Weather.cpp. Координаты мира в сантиметрах.
float2 p = PositionWS.xy;
// Крупные впадины определяют сток, мелкая фактура размывает береговую линию.
float2 q=p+float2(sin(p.y*.054),cos(p.x*.042))*11.;
float depth=.43+.17*sin(q.x*.043+q.y*.016)+.19*cos(q.y*.052-q.x*.012)+.1*cos(q.x*.08+q.y*.04)+.125*(Basin-.55);
float pool=smoothstep(.567,.599,depth-(1.-Wetness)*.49)*Wetness*(1.-smoothstep(.15,1.1,abs(PositionWS.z)));
float2 slope = StoneN.xy * lerp(1.,.06,pool);
float2 cell=floor(p/42.);
float2 local=frac(p/42.)-.5;
float key=(cell.x+25.)*97.+(cell.y+25.)*163.;
float epoch=RainTime*.85+frac(key*.0137);
float tick=floor(epoch);
float age=frac(epoch)/.85;
float2 center=(frac(float2(key*.037+tick*.313,key*.081+tick*.667))-.5)*.48;
float2 delta=(local-center)*42.;
float radius=length(delta);
float front=radius-age*29.;
float wave=sin(front*2.75)*exp(-abs(front)*.64);
wave+=.48*sin((front+3.2)*2.75)*exp(-abs(front+3.2)*.75);
wave*=saturate(age*32.)*saturate(1.-age*1.96)*(1.-smoothstep(18.,20.9,max(abs(local.x),abs(local.y))*42.));
slope+=delta/max(.1,radius)*wave*(.15+.21*pool)*Rain*(1.-smoothstep(.35,2.,abs(PositionWS.z)));
float rough=lerp(.52,lerp(.23,.037,pool),Wetness);
float glint=wave*Rain*(.22+1.4*pool)*(1.-smoothstep(.35,1.,abs(PositionWS.z)));
// Контакт остаётся под плодом, даже когда прямой свет исчезает в сумерках.
// Единица расстояния — радиус плода с поправкой на высоту над поверхностью.
struct FruitShadow
{
    float sampleShade(float2 p, float3 FruitFootprint, float FruitOpacity, float3 CastShape, float CastOpacity)
    {
        float2 offset=(p-FruitFootprint.xy)*FruitFootprint.z;
        float contact=FruitOpacity*(1.-smoothstep(.32,1.89,length(offset)));
        // Мягкая проекция вытягивается вдоль падающих лучей. При свете в зените она круглая.
        float2 axis=CastShape.xy*rsqrt(max(dot(CastShape.xy,CastShape.xy),.0001));
        float2 projected=offset-CastShape.xy;
        projected-=axis*dot(axis,projected)*CastShape.z;
        float castShade=CastOpacity*(1.-smoothstep(.48,1.42,length(projected)));
        return contact+castShade*(1.-contact);
    }
};
FruitShadow fruitShadow;
float fruitShade=fruitShadow.sampleShade(p,FruitFootprint,FruitOpacity,CastShape,CastOpacity);
if (ExtraFruitOpacity>0.)
    fruitShade=max(fruitShade,fruitShadow.sampleShade(p,ExtraFruitFootprint,ExtraFruitOpacity,ExtraCastShape,ExtraCastOpacity));
// Впадины и швы принимают тень. Верхушки препятствий остаются освещёнными.
float ground=1.-smoothstep(1.5,6.,PositionWS.z);
float shade=fruitShade*ground;
rough=lerp(rough,max(rough,.38),pool*shade);
return float4(slope,rough,max(.08,1.-Wetness*(.24+.38*pool)+glint)*(1.-shade));
