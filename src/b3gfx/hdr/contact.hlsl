// Same reverse-Z scene and half-size targets as ao.frag. Slot 1 initially
// contains moving depth, then the previous pass's visibility and range.
#ifdef __spirv__
#define COMBINED [[vk::combinedImageSampler]]
#else
#define COMBINED
#endif
COMBINED Texture2D<float4> sceneDepth : register(t0, space2);
COMBINED SamplerState sceneS : register(s0, space2);
COMBINED Texture2D<float4> aux : register(t1, space2);
COMBINED SamplerState auxS : register(s1, space2);
cbuffer Contact : register(b0, space3) {
    column_major float4x4 invVP, vp;
    float4 a, stepUV, cameraRight, eye, options;
    uint4 tiles[5];
    float4 tuning; // environment radius, bias, contrast, falloff
    float4 vehicle; // chassis, tyres, softness, count
    float4 cars[72];
};
float dep(float2 uv) { return sceneDepth.SampleLevel(sceneS,uv,0).r; }
float2 pairAt(float2 uv) { return aux.SampleLevel(auxS,uv,0).rg; }
float3 world(float2 uv, float d) {
    float4 p = mul(invVP,float4(uv*float2(2,-2)+float2(-1,1),d,1));
    return p.xyz / max(p.w,1e-8);
}
float3 shorter(float3 x,float3 y) { return dot(x,x)<dot(y,y)?x:y; }
float4 result(float v,float z) { return float4(v,z,0,1); }
float4 display(float v) {
    float g = a.x==2 ? v*(128.0/255.0) : v;
    return float4(g,g,g,1);
}
// Soft shadows on stationary receivers near the vehicle's live ground plane.
float groundVisibility(float3 p, float3 n) {
    float shade=0;
    [loop] for (int c=0;c<int(vehicle.w);++c) {
        int baseIndex=c*9;
        float4 origin=cars[baseIndex];
        float4 up=cars[baseIndex+1], fw=cars[baseIndex+2];
        float3 delta=p-origin.xyz;
        float h=abs(dot(delta,up.xyz));
        if(h>0.28 || abs(dot(n,up.xyz))<0.55) continue;
        float3 side=cross(up.xyz,fw.xyz);
        float2 xy=abs(float2(dot(delta,side),dot(delta,fw.xyz)));
        float2 edge=xy-float2(up.w,fw.w);
        if(any(edge>1.2)) continue;
        float body=1-smoothstep(-0.20,vehicle.z,length(max(edge+0.18,0.0))-0.18);
        float tyre=0;
        [loop] for(int w=0;w<6;++w) {
            float4 wheel=cars[baseIndex+3+w];
            if(wheel.w<=0) continue;
            float3 rel=p-wheel.xyz;
            float2 xyWheel=float2(dot(rel,side),dot(rel,fw.xyz)*0.72);
            tyre=max(tyre,wheel.w*(1-smoothstep(0.06,0.19+0.42*vehicle.z,length(xyWheel))));
        }
        float contactShade=1-(1-0.8*vehicle.x*body)*(1-0.95*vehicle.y*tyre);
        shade=max(shade,contactShade*origin.w*(1-smoothstep(0.06,0.28,h)));
    }
    return 1-shade;
}
static const float bayer[16]={0,8,2,10,12,4,14,6,3,11,1,9,15,7,13,5};
float4 main(float2 uv:TEXCOORD0, float4 pos:SV_Position) : SV_Target0 {
    uint2 tile = min(uint2(uv*float2(32,20)),uint2(31,19));
    bool activeTile = options.x != 0 || (tiles[tile.y / 4][tile.y % 4] & (1u << tile.x)) != 0;
    if (options.w==4 && a.x==1 && uv.x<0.5) return display(1);
    if (options.w==2 || options.w==3) {
        if (a.x==0) {
            float z0 = dep(uv);
            bool mark = options.w==3 ? activeTile : (z0>0 && pairAt(uv).x==z0);
            return result(mark?1.0:0.0,0);
        }
        return a.x==3 ? result(pairAt(uv).x,0) : display(pairAt(uv).x);
    }
    bool halfPass = a.x==0 || a.x==3;
    if (options.w==6 || options.w==7) {
        if (a.x!=0) {
            float3 dbg=aux.SampleLevel(auxS,uv,0).rgb;
            return float4(a.x==3 ? dbg : dbg*(128.0/255.0),1);
        }
        activeTile=true;
    }
    if (options.w==5 && a.x!=0)
        return a.x==3 ? result(pairAt(uv).x,0) : display(pairAt(uv).x);
    [branch] if (!activeTile) return halfPass ? result(1,0) : display(1);
    if (a.x==3) {
        float2 c = pairAt(uv);
        [branch] if (c.y<=0) return result(1,0);
        float2 sum = float2(0,0);
        [unroll] for(int j=-2;j<=1;++j)
            [unroll] for(int i=-2;i<=1;++i) {
                float2 o = pairAt(uv+float2(i,j)*stepUV.zw);
                float w = o.y>0 ? exp(-abs(o.y-c.y)/(0.03*c.y+0.1)) : 0;
                sum += float2(o.x,1)*w;
            }
        return result(sum.x/max(sum.y,1e-6),c.y);
    }
    // Half-size pixel centres fall on boundaries in the full-size depth image.
    if(a.x==0) uv=(floor(uv/stepUV.xy)+0.5)*stepUV.xy;
    float d = dep(uv);
    if (d<=0 && (options.w==6 || options.w==7)) return float4(0,0,0,1);
    if (d<=0) return halfPass ? result(1,0) : display(1);
    float3 p = world(uv,d);
    float z = length(eye.xyz-p);
    if (options.w==6) {
        float depthGrey=saturate(z/max(options.z,1.0));
        return float4(depthGrey,depthGrey,depthGrey,1);
    }
    if (options.w!=7 && options.z>0 && z>=options.z) return halfPass ? result(1,0) : display(1);
    if (a.x!=0) {
        float2 pixel = uv/stepUV.zw-0.5;
        float2 f = frac(pixel);
        float2 sum = float2(0,0);
        [unroll] for(int j=0;j<2;++j)
            [unroll] for(int i=0;i<2;++i) {
                float2 o = pairAt((floor(pixel)+0.5+float2(i,j))*stepUV.zw);
                float bw = (i==0?1-f.x:f.x)*(j==0?1-f.y:f.y);
                float w = o.y>0 ? (bw+0.001)*exp(-abs(o.y-z)/(0.02*z+0.05)) : 0;
                sum += float2(o.x,1)*w;
            }
        float visibility=sum.y>1e-5 ? sum.x/sum.y : 1;
        return display(pow(saturate(visibility),options.w==8 ? 1.0 : tuning.z));
    }
    float2 x=float2(stepUV.x,0), y=float2(0,stepUV.y);
    float3 dx=shorter(world(uv+x,dep(uv+x))-p,p-world(uv-x,dep(uv-x)));
    float3 dy=shorter(world(uv+y,dep(uv+y))-p,p-world(uv-y,dep(uv-y)));
    float3 n=cross(dx,dy);
    float len=length(n);
    if (len<1e-10 || len>1e10) return options.w==7 ? float4(0,0,0,1) : result(1,z);
    n *= (dot(n,eye.xyz-p)<0 ? -1.0 : 1.0)/len;
    if (options.w==7) return float4(n*0.5+0.5,1);
    bool receiver=pairAt(uv).x==d;
    float fade=options.z>0 ? 1-smoothstep(0.7*options.z,options.z,z) : 1;
    float ground=1;
    [branch] if (!receiver && vehicle.w>0) ground=lerp(1.0,groundVisibility(p,n),fade);
    if (options.w==8 || (options.x==0 && options.y==0)) return result(ground,z);
    float radius=receiver || options.x<=0 ? a.z : (options.y==0 ? tuning.x : max(tuning.x,a.z));
    float4 edge=mul(vp,float4(p+cameraRight.xyz*radius,1));
    float rx=min(abs(0.5*edge.x/max(edge.w,1e-6)+0.5-uv.x),0.12);
    if (rx<2*stepUV.x) return result(ground,z);
    uint2 q=uint2(pos.xy)&3u;
    float noise=(bayer[4*q.y+q.x]+0.5)/16;
    float occ=0;
    [loop] for(int i=0;i<int(a.w);++i) {
        float angle=float(i)*2.39996323+noise*6.2831853;
        float t=(float(i)+frac(noise*4+0.5))/a.w;
        float2 st=uv+float2(cos(angle),sin(angle)*stepUV.y/stepUV.x)*rx*t;
        if (any(st<0) || any(st>=1)) continue;
        st=(floor(st/stepUV.xy)+0.5)*stepUV.xy;
        float ds=dep(st);
        if (ds<=0) continue;
        float3 v=world(st,ds)-p;
        float vv=dot(v,v);
        float h=dot(n,v)*rsqrt(vv+1e-6);
        // Both passes rasterise the same vertices into identical depth formats.
        bool moving=receiver || pairAt(st).x==ds;
        float gain=options.x<0 ? a.y : (moving ? options.y : options.x);
        float reach=moving ? a.z : tuning.x;
        float weight=saturate(1-vv/(reach*reach));
        weight=tuning.w==0 ? sqrt(weight) : (tuning.w==2 ? weight*weight : weight);
        occ+=gain*max(h-tuning.y,0.0)*weight;
    }
    return result(ground*saturate(1-2.5*occ*fade/a.w),z);
}
