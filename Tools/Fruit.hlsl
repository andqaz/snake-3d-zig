// Материал плода. Локальные координаты в сантиметрах не скользят при повороте и укусе.
// Первый дополнительный канал содержит XY, второй — Z и шероховатость кожуры.
float3 p=float3(LocalXY,HeightFinish.x);
float rough=HeightFinish.y;
float footprint=max(length(ddx(p)),length(ddy(p)));
float3 q=p*.76;
float3 cell=floor(q);
float3 t=frac(q);
t=t*t*(3.-2.*t);
float4 idx=dot(cell,float3(1,57,113))+float4(0,1,57,58);
float4 n=lerp(frac(sin(idx)*12453.8),frac(sin(idx+113.)*12453.8),t.z);
float2 pair=lerp(n.xz,n.yw,t.x);
float cloud=lerp(pair.x,pair.y,t.y)-.5;
float fine=1.-smoothstep(.14,.85,footprint);
float3 grain=frac(floor(p*5.3)*float3(.1031,.1030,.0973));
grain+=dot(grain,grain.yzx+33.33);
float fleck=frac((grain.x+grain.y)*grain.z);
float3 dye=Pigment*(1.+.23*cloud+fine*(fleck-.5)*.19);
float spot=length(frac(q)-.5);
float pores=(1.-smoothstep(.048,.15,spot))*fine*smoothstep(.53,.8,n.x);
dye=lerp(dye,float3(.79,.57,.21),pores*.48);
return float4(dye,saturate(rough+.095*cloud+.12*fine*(fleck-.5)));
