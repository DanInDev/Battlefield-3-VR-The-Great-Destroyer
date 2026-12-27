#pragma once

// The shaders of the tank's cabin (cabindraw.cpp; docs/research/tank-cabin.md), all the mod's own. Shader model 4.0 is enough for every one of them.
//
// Colours are linear light in here; what is written has gone through the tone curve and is turned into display values by the target (an _SRGB one).
// Places are in cabin space, metres. Matrices are rows: a place goes through one with three dots.

namespace cabinshaders {

// What every one of them shares.
constexpr char kCommon[] = R"(
cbuffer Eye : register(b0) {
    float4 clipX, clipY, clipW;        // a place to the screen; its depth is near / away: 1 at the near plane, 0 far off
    float4 eyeAt;                      // xyz: the eye; w: the near plane
    float4 ray;                        // a pixel's middle to the tangents it is seen at: x * .x + .y, y * .z + .w
    float4 seen0, seen1, seen2;        // the eye's own axes into the cabin's
    float4 own0, own1, own2;           // the cabin's directions into the camera of the eye's own picture of outside ...
    float4 left0, left1, left2;        // ... and of the left eye's, the one shown flat
    float4 ownPlace, leftPlace;        // tangents to the texture: x * .x + .y, y * .z + .w
    float4 ownPart, leftPart;          // the picture's part of the texture: least u, v, most u, v
    float4 texels;                     // the own texture's width and height, the left one's
    float4 flat0, flat1, flat2;        // a place on the glass (-1 to 1 to the right and up, 1) into the cabin's directions, shown flat
    float4 blend;                      // x: 0 a window, 1 a flat picture; y: how much of the left eye's picture; z: 1: the textures give linear light by themselves
};
cbuffer Look : register(b1) {
    float4 upper, upperSize;           // the upper monitor's glass: its middle; half its width and height, and one over each
    float4 lower, lowerSize;
    float4 dome, domeLight;            // the lamp under the roof: its middle and radius; its light on a face a metre away
    float4 monitorLight, skyLight, alarmLight, lowerLight;   // each lamp's colour as it is now (the first two: times the picture's own, seen below)
    float4 shot;                       // rgb: a shot's light through the glasses; w: 0..1
    float4 fade;                       // x: 1 all there, 0 black; y: the noise's place in time; z: how strongly the cabin is lit; w: seconds
    float4 map;                        // x, y: the hull's sine and cosine; z: how far apart the rings are (of half the glass' height); w: the sight's half field (tangent)
    float4 airLeast, airOver;          // the grid of the light in the air
    float4 room;                       // rgb: the lit steel all round, as glass mirrors it and as the game's artists painted light on it; w: the red lamp, 0..1
    float4 lamps;                      // rgb: how strong all steady lamps are now, each colour for itself (red while the tank is hit)
};
cbuffer Material : register(b2) {
    float4 tint;                       // rgb: times the texture; a: how much of the texture's own colour (0: the tint alone)
    float4 shine;                      // x: what it throws back like a mirror; y: how rough; z: how much the shine's texture says; w: how much the normals' one
                                       // (the steel: how much grey its blackest paint gets)
    float4 detail;                     // x: how often the fine marks repeat, a metre (what moves: over the texture); y: how deep they are; z: how much they stain; w: metal
    float4 glow;                       // rgb: shines by itself, times its own colour; w: which moving thing this is (its own shadow isn't thrown on it), -1 none
    float4 more;                       // the steel: x, y: how often its bare metal and its dirt repeat, a metre, z, w: how much of them; a lens: its ribs, how deep, 1 round, 1 the red one
    float4 sort;                       // x: how much light is painted on; y: how much shade; z: what it is: 0 plain, 1 a glove, 2 a sleeve (the steel: 1: worn at
                                       // its edges, uv.z says where); w: how much smoothness its textures say
};
SamplerState often : register(s0);     // the steel's textures, seen from any slant
SamplerState smooth : register(s1);    // pictures: no further than their edges
SamplerState air : register(s2);

float3 ToLinear(float3 c) { return c <= 0.04045 ? c / 12.92 : pow(max((c + 0.055) / 1.055, 0.0001), 2.4); }
float3 ToDisplay(float3 c) { return c <= 0.0031308 ? c * 12.92 : 1.055 * pow(max(c, 0.0000001), 1.0 / 2.4) - 0.055; }
float Grey(float3 c) { return dot(c, float3(0.2126, 0.7152, 0.0722)); }
float Sq(float x) { return x * x; }

float4 ToScreen(float3 at) {
    float4 p = float4(at, 1);
    return float4(dot(p, clipX), dot(p, clipY), eyeAt.w, dot(p, clipW));
}
// One step of the display's 256, spread: no bands in the dark.
float Noise(float2 pixel) { return frac(52.9829189 * frac(dot(pixel + fade.y, float2(0.06711056, 0.00583715)))) - 0.5; }
// The cabin's light to what the display shows: nothing clips, the dark keeps its depth and a breath of the cold green of the instruments.
float3 Tone(float3 c, float2 pixel) {
    float g = Grey(c);
    c = lerp(c, g * float3(0.88, 1.03, 1.02), 0.12 * saturate(1.0 - g * 4.0));
    c = c * (1.0 + c * 0.12) / (1.0 + c);
    c = c * (c + 0.012) / (c + 0.016) + float3(0.0011, 0.0013, 0.0013);   // (a breath of light in the air: no gap is a black hole)
    c *= fade.x;
    return max(0.0, c + Noise(pixel) * (2.0 * sqrt(c) + 0.004) / 255.0);
}
)";

// The steel, the hands, the sticks, the toy. STILL: a corner brings its own light (cabinlight.h); else it moves and takes it out of the air round it.
// INSIDE: the steel's own paint; else cloth, leather, skin, the toy. THINGS: what moves throws its shade on it.
constexpr char kSolid[] = R"(
struct Mid {
    float4 pos : SV_Position;
    float4 at : AT;                    // w, and the normal's w: where in the fine marks, metres
    float4 uv : UV;                    // zw: the second place in the textures, the painted light's
    float4 normal : NORMAL;
    float4 tangent : TANGENT;          // w: the bitangent's sign
    centroid float4 light1 : LIGHTA;   // the lamps' light on the face; w: one over what their way gives there
    centroid float4 way1 : WAYA;       // where it comes from (its length: how much from one side alone); w: 1.05 less that length
    centroid float4 light2 : LIGHTB;   // the same of what changes: the monitor, daylight, the red lamp, a shot
    centroid float4 way2 : WAYB;
    centroid float4 seen : SEEN;       // how much is seen from here of the dome lamp, the upper monitor, the lower one, daylight
    centroid float4 sky : SKY;         // daylight's own way, and how open it lies
};
Texture2D means : register(t8);        // 0: the mean colour of what the upper monitor shows, 1: of the sky, 2: of the ground

void Lit(inout Mid o, float3 n, float3 steady, float3 one, float3 w0, float3 w1, float3 w2, float3 w3) {
    float3 m = means.Load(int3(0, 0, 0)).rgb * monitorLight.rgb + shot.rgb * 0.6;
    float3 s = means.Load(int3(1, 0, 0)).rgb * skyLight.rgb + shot.rgb;
    float3 a = m * one.x, b = s * one.y, c = alarmLight.rgb * one.z;
    float ga = Grey(a) + 1e-7, gb = Grey(b), gc = Grey(c);
    float3 w = (w1 * ga + w2 * gb + w3 * gc) / (ga + gb + gc);
    o.light1.rgb = steady * lamps.rgb, o.light2.rgb = a + b + c;
    o.way1 = float4(w0, 1.05 - min(length(w0), 1.0)), o.way2 = float4(w, 1.05 - min(length(w), 1.0));
    o.light1.w = 1.0 / (max(dot(n, w0), 0.0) + o.way1.w), o.light2.w = 1.0 / (max(dot(n, w), 0.0) + o.way2.w);
}

#ifdef STILL
struct Corner {
    float3 at : POSITION;
    float4 normal : NORMAL;            // w: the bitangent's sign
    float4 tangent : TANGENT;          // w: how open it lies
    float4 uv : TEXCOORD0;             // zw: the fine marks'
    float2 uv2 : TEXCOORD1;
    float4 steady : LIGHTA;            // w: dome seen
    float4 one : LIGHTB;               // monitor, daylight, red lamp; w: upper monitor seen
    float4 way0 : WAYA;                // w: lower monitor seen
    float4 way1 : WAYB;                // w: daylight seen
    float4 way2 : WAYC;
    float4 way3 : WAYD;
};
void Vs(Corner i, out Mid o) {
    o = (Mid)0;
    o.pos = ToScreen(i.at), o.at = float4(i.at, i.uv.z), o.uv = float4(i.uv.xy, i.uv2);
    o.normal = float4(i.normal.xyz, i.uv.w), o.tangent = float4(i.tangent.xyz, i.normal.w);
    Lit(o, i.normal.xyz, i.steady.rgb, i.one.xyz, i.way0.xyz, i.way1.xyz, i.way2.xyz, i.way3.xyz);
    o.seen = float4(i.steady.w, i.one.w, i.way0.w, i.way1.w);
    o.sky = float4(i.way2.xyz, i.tangent.w);
}
#endif
#ifdef MOVES
struct Corner {
    float3 at : POSITION;
    float3 normal : NORMAL;
    float4 tangent : TANGENT;
    float2 uv : TEXCOORD0;
    uint4 bone : BONE;
    float4 weight : WEIGHT;
    float open : OPEN;
    float2 uv2 : TEXCOORD1;
};
cbuffer Bones : register(b3) { float4 bones[64 * 3]; };
Texture3D air0 : register(t0);         // the lamps' mean light all round, dome seen
Texture3D air1 : register(t1);         // where from (its first moment), lower monitor seen
Texture3D air2 : register(t2);         // the monitor's: where from, mean
Texture3D air3 : register(t3);         // daylight's
Texture3D air4 : register(t4);         // the red lamp's
Texture3D air5 : register(t5);         // upper monitor seen, daylight seen

// What a face turned to n gets of light whose mean and first moment are known.
float Face(float mean, float3 moment, float3 n, out float3 way) {
    float l = length(moment), s = min(l / max(mean, 1e-6), 1.0);
    way = l > 1e-6 ? moment / l : 0.0;
    float q = 0.5 + 0.5 * dot(n, way), p = 1.0 + 2.0 * s, a = (1.0 - s) / (1.0 + s);
    way *= s;
    return mean * (a + (1.0 - a) * (p + 1.0) * pow(max(q, 0.0001), p));
}
void Vs(Corner i, out Mid o) {
    o = (Mid)0;
    float4 r0 = 0, r1 = 0, r2 = 0;
    [unroll] for (int k = 0; k < 4; ++k) {
        uint b = min(i.bone[k], 63) * 3;
        r0 += bones[b] * i.weight[k], r1 += bones[b + 1] * i.weight[k], r2 += bones[b + 2] * i.weight[k];
    }
    float4 p = float4(i.at, 1);
    o.at = float4(dot(r0, p), dot(r1, p), dot(r2, p), i.uv2.x * 3.0);
    o.pos = ToScreen(o.at.xyz), o.uv = float4(i.uv, i.uv2);
    float3 n = float3(dot(r0.xyz, i.normal), dot(r1.xyz, i.normal), dot(r2.xyz, i.normal));
    n = n / max(length(n), 1e-6);
    o.normal = float4(n, i.uv2.y * 3.0);
    o.tangent = float4(dot(r0.xyz, i.tangent.xyz), dot(r1.xyz, i.tangent.xyz), dot(r2.xyz, i.tangent.xyz), i.tangent.w);
    float3 w = (o.at.xyz - airLeast.xyz) * airOver.xyz;
    float4 a0 = air0.SampleLevel(air, w, 0), a1 = air1.SampleLevel(air, w, 0), a2 = air2.SampleLevel(air, w, 0), a3 = air3.SampleLevel(air, w, 0);
    float4 a4 = air4.SampleLevel(air, w, 0), a5 = air5.SampleLevel(air, w, 0);
    float3 w0, w1, w2, w3, one;
    float mean = max(dot(a0.rgb, float3(0.3, 0.6, 0.1)), 1e-6);
    float3 steady = a0.rgb * (Face(mean, a1.xyz, n, w0) / mean);
    one.x = Face(a2.w, a2.xyz, n, w1), one.y = Face(a3.w, a3.xyz, n, w2), one.z = Face(a4.w, a4.xyz, n, w3);
    // (Its own folds and the fingers beside each other: darker in between.)
    float own = i.open * (0.35 + 0.65 * i.open);
    Lit(o, n, steady * own, one * own, w0, w1, w2, w3);
    o.seen = float4(a0.w, a5.x, a1.w, a5.y) * own;
    o.sky = float4(w2, own);
}
#endif

Texture2D colourMap : register(t0);
Texture2D normalMap : register(t1);
Texture2D shineMap : register(t2);
Texture2D fineMap : register(t3);      // the mod's own fine marks: xy the slope, z rough, w stain
Texture2D moreMap : register(t4);      // the steel: bare metal shining through its paint; a sleeve: its camouflage
Texture2D maskMap : register(t5);      // the steel: dirt; a glove: how smooth it is; a sleeve: where the camouflage is, and what colour it has elsewhere
Texture2D paintMap : register(t6);     // the steel: the light the game's artists painted into it; a sleeve: the shade of its folds

// The moving things as round rods: what lies close to one, or behind it from the light, is darker.
cbuffer Things : register(b4) {
    float4 ball[5];                    // each thing's middle, and the square of how far its shadow goes (0: not there): the arms, the toy, the sticks
    float4 rods[5];                    // x, y: from which rod to which
    float4 rodA[24];                   // one end, and how thick
    float4 rodB[24];                   // from it to the other end, and one over its length's square
};
float Free(float3 at, float3 n, float3 way) {
    float free = 1.0, s = min(length(way), 1.0);
    float3 l = way / max(s, 0.001);
    [loop] for (int g = 0; g < 5; ++g) {
        float3 far_ = ball[g].xyz - at;
        [branch] if (dot(far_, far_) < ball[g].w && (g < 2 ? abs(glow.w) > 0.5 : (float)g != glow.w)) {   // (both arms are one mesh: neither shades the other)
            [loop] for (int k = (int)rods[g].x; k < (int)rods[g].y; ++k) {
                float3 p = at - rodA[k].xyz;
                float3 v = rodB[k].xyz * saturate(dot(p, rodB[k].xyz) * rodB[k].w) - p;
                float over = rsqrt(dot(v, v) + 1e-8);
                v *= over;
                float part = min(Sq(rodA[k].w * over), 1.0);
                float x = saturate(dot(l, v));
                x *= x;
                free *= 1.0 - min(part * ((1.0 - s) * saturate(dot(n, v) + 0.1) + s * 2.2 * x * x), 0.93);
            }
        }
    }
    return free;
}

// A shine's lobe about the half way between the light and the eye (x: the cosine to the normal).
float Lobe(float x, float a2) { float d = x * x * (a2 - 1.0) + 1.0; return a2 / (d * d + 1e-7); }
// A flat lamp facing +z, seen in the face: how much of the way back `r`, as wide as the face is rough, falls on it.
float Mirrored(float3 at, float3 r, float3 mid, float2 size, float a) {
    float t = (mid.z - at.z) / min(r.z, -0.0001);
    if (t <= 0.0 || r.z >= -0.0001)
        return 0.0;
    float2 o = abs(at.xy + r.xy * t - mid.xy);
    float2 w = a * t * float2(1.3, 1.3) + 0.004;
    float2 c = saturate((size + w - o) / (2.0 * w)) * min(1.0, size / w);
    return c.x * c.y;
}

float4 Ps(Mid i) : SV_Target {
    float3 base = lerp(float3(1, 1, 1), colourMap.Sample(often, i.uv.xy).rgb, tint.a);
    float4 shiny = shineMap.Sample(often, i.uv.xy);
    float mirror, rough, metal = detail.w;
    float2 slope;
#ifdef INSIDE
    float2 marks = float2(i.at.w, i.normal.w);
    float4 fine = fineMap.Sample(often, marks * detail.x) * 2.0 - 1.0;
    float3 worn = moreMap.Sample(often, marks * more.x).rgb;
    float dirt = maskMap.Sample(often, marks * more.y).r;
    float3 painted = paintMap.Sample(often, i.uv.zw).rgb;
    float bare = Grey(worn);
    base += shine.w * saturate(1.0 - Grey(base) * 12.0);    // (parts nobody was to see were painted black)
    base = (base + worn * more.z) * tint.rgb * lerp(1.0, dirt, more.w);
    slope = fine.xy * detail.y;
    mirror = shine.x * (1.0 + shiny.r * shine.z) + bare * 0.12;
    rough = saturate(shine.y + (0.5 - dirt) * 0.22 + fine.z * 0.10 - bare * 0.18);
    float worn_ = sort.z * smoothstep(0.42, 0.62, i.uv.z * 0.62 + (0.62 - dirt) * 0.55 + fine.w * 0.30);   // (the mod's own handles: the paint gone at the edges)
    base = lerp(base, float3(0.27, 0.27, 0.25) * (0.6 + 0.6 * dirt), worn_), metal = lerp(metal, 0.8, worn_), rough = lerp(rough, 0.52, worn_);
#else
    float4 fine = fineMap.Sample(often, i.uv.xy * detail.x) * 2.0 - 1.0;
    slope = (normalMap.Sample(often, i.uv.xy).xy * 2.0 - 1.0) * shine.w + float2(fine.x, -fine.y) * detail.y;
    float smooth_ = shiny.g * 0.5;
    [branch] if (sort.z > 1.5) {        // a sleeve: the camouflage under the cloth's own folds and wear
        float4 where = maskMap.Sample(often, i.uv.xy);
        float3 cloth = lerp(where.rgb, moreMap.Sample(often, i.uv.xy * more.x).rgb, where.a);
        base *= tint.rgb;
        base += (2.0 * cloth * base - base) * (1.0 - (shiny.g + shiny.b) * more.y);
        base *= paintMap.Sample(often, i.uv.xy).rgb;
        smooth_ = shiny.r;
    } else {
        base *= tint.rgb;
        [branch] if (sort.z > 0.5)      // a glove
            smooth_ = maskMap.Sample(often, i.uv.xy).r;
    }
    mirror = shine.x + shiny.r * shine.z;
    rough = saturate(lerp(shine.y, 1.0 - 0.75 * smooth_, sort.w) + fine.z * 0.08);
#endif
    base *= 1.0 + fine.w * detail.z;
    float3 at = i.at.xyz, n0 = normalize(i.normal.xyz), t = i.tangent.xyz - n0 * dot(i.tangent.xyz, n0);
    t = t * rsqrt(max(dot(t, t), 1e-8));
    float3 b = cross(n0, t) * i.tangent.w;
    float3 n = normalize(t * slope.x + b * slope.y + n0 * sqrt(max(1.0 - dot(slope, slope), 0.05)));
    float3 v = normalize(eyeAt.xyz - at);
    float open = i.sky.w;

    // Bumps too fine for the pixels make it rougher instead of sparkling.
    float3 nx = ddx(n), ny = ddy(n);
    float a2 = min(Sq(Sq(max(rough, 0.12))) + min(0.6 * (dot(nx, nx) + dot(ny, ny)), 0.30), 1.0);
    float a = sqrt(a2);

    float free = 1.0;
#ifdef THINGS
    free = Free(at, n, i.way1.xyz);
#endif
    float3 light = i.light1.rgb * clamp((dot(n, i.way1.xyz) + i.way1.w) * i.light1.w, 0.0, 2.6) +
                   i.light2.rgb * clamp((dot(n, i.way2.xyz) + i.way2.w) * i.light2.w, 0.0, 2.6);
#ifdef INSIDE
    light = light * lerp(1.0, painted, sort.y) + painted * sort.x * room.rgb;
#endif
    light *= free;

    // The shine: the lamp under the roof, both monitors, daylight, and the light all round. (Most of the steel sees only one or two of them.)
    float nv = saturate(dot(n, v)) + 1e-4;
    float3 r = 2.0 * dot(n, v) * n - v;
    float3 f0 = lerp(mirror.xxx, base, metal);
    float edge = Sq(Sq(1.0 - nv)) * (1.0 - nv);
    float3 back = f0 + (max(1.0 - rough, f0) - f0) * edge;
    float k = a * 0.5 + 0.05;
    float3 shines = 0.0;
    [branch] if (i.seen.x > 0.002) {
        float3 l = dome.xyz - at;
        float3 c = dot(l, r) * r - l;
        l += c * saturate(dome.w * rsqrt(max(dot(c, c), 1e-8)));
        float d2 = dot(l, l);
        l *= rsqrt(d2);
        float nl = saturate(dot(n, l));
        float wide = saturate(a + dome.w * 0.4 * rsqrt(d2));
        nl *= saturate(l.y * 5.0 + 0.1);     // (it shines down)
        shines += domeLight.rgb * (i.seen.x * nl * Lobe(saturate(dot(n, normalize(l + v))), a2) * Sq(a / wide) / (d2 * 4.0 * (nl * (1.0 - k) + k) * (nv * (1.0 - k) + k)));
    }
    float3 m = means.Load(int3(0, 0, 0)).rgb * monitorLight.rgb + shot.rgb * 0.6;
    [branch] if (i.seen.y > 0.002)
        shines += m * (0.9 * i.seen.y * Mirrored(at, r, upper.xyz, upperSize.xy, a));
#ifndef INSIDE                          // (the map is too dim to be seen on dull steel)
    [branch] if (i.seen.z > 0.002)
        shines += lowerLight.rgb * (0.9 * i.seen.z * Mirrored(at, r, lower.xyz, lowerSize.xy, a));
#endif
    [branch] if (i.seen.w > 0.0005) {
        float s = length(i.sky.xyz);
        float3 l = i.sky.xyz / max(s, 1e-4);
        float w2 = min(a2 + Sq(1.0 - s) * 0.7 + 0.03, 1.0);
        float3 day = means.Load(int3(1, 0, 0)).rgb * skyLight.rgb + shot.rgb;
        shines += day * (i.seen.w * skyLight.w * saturate(dot(n, l)) * Lobe(saturate(dot(n, normalize(l + v))), w2));
    }
    shines += (i.light1.rgb * clamp((dot(r, i.way1.xyz) + i.way1.w) * i.light1.w, 0.0, 1.6) +
               i.light2.rgb * clamp((dot(r, i.way2.xyz) + i.way2.w) * i.light2.w, 0.0, 1.6)) * (0.55 * open);
    shines *= free * free;

    float3 c = (base * (1.0 - metal * 0.85) * light + back * shines) * fade.z + base * glow.rgb;
    return float4(Tone(c, i.pos.xy), 1.0);
}
)";

// The two monitors, the glasses that show outside, the lamps' own faces.
constexpr char kGlass[] = R"(
struct Mid {
    float4 pos : SV_Position;
    float3 at : AT;
    float3 normal : NORMAL;
    float3 tangent : TANGENT;
    float4 uv : UV;                    // a vision block, a lens: where on it, -1 to 1, and half its width and height; else the place in its texture
};
void Vs(float3 at : POSITION, float4 normal : NORMAL, float4 tangent : TANGENT, float4 uv : TEXCOORD, out Mid o) {
    o.pos = ToScreen(at), o.at = at, o.normal = normal.xyz, o.tangent = tangent.xyz, o.uv = uv;
}
Texture2D own : register(t0);          // the eye's own picture of outside, and the left eye's
Texture2D left : register(t1);
Texture2D blurred : register(t2);      // the left one, small
Texture2D face : register(t3);         // a lamp's or a screen's own picture
Texture2D means : register(t8);

// The dome lamp and the dim room on a glass.
float3 Glass(float3 at, float3 n, float3 v, float rough) {
    float nv = saturate(dot(n, v));
    float3 r = 2.0 * dot(n, v) * n - v;
    float back = 0.04 + 0.96 * Sq(Sq(1.0 - nv)) * (1.0 - nv);
    float3 l = dome.xyz - at;
    float d = length(l), away = length(cross(l, r)) / max(d * (dome.w / max(d, 0.1) + rough), 1e-3);
    float lamp = dot(l, r) > 0.0 ? exp(-away * away) : 0.0;
    return back * room.rgb * (lamp * 9.0 + 0.10 + 0.14 * saturate(r.y));
}

float3 Taken(Texture2D from, float2 uv, float4 part, float2 size) {
    float2 half_ = 0.5 / size;
    return from.SampleLevel(smooth, clamp(uv, part.xy + half_, part.zw - half_), 0).rgb;
}
// The picture at uv, a screen's pixel being dx by dy of it: one look where it is no smaller than it was drawn, else enough of them that no thin line
// comes and goes. Between the two without a jump. Sums are taken of light, not of display values.
float3 Look_(Texture2D from, float2 uv, float2 dx, float2 dy, float4 part, float2 size) {
    float2 wide = float2(length(dx * size), length(dy * size));
    float2 more = sqrt(saturate((wide * wide - 1.02) / (wide * wide)));
    float3 c;
    [branch] if (max(more.x, more.y) <= 0.0) {
        c = Taken(from, uv, part, size);
        c = blend.z > 0.5 ? c : ToLinear(c);
    } else {
        // Six by six looks under a kernel a little sharper than a pixel's own box is wide: letters stay letters.
        const float where[6] = {-1.25, -0.75, -0.25, 0.25, 0.75, 1.25};
        const float much[6] = {-0.045, 0.110, 0.435, 0.435, 0.110, -0.045};
        c = 0.0;
        [unroll] for (int y = 0; y < 6; ++y)
            [unroll] for (int x = 0; x < 6; ++x) {
                float3 t = Taken(from, uv + dx * (where[x] * more.x) + dy * (where[y] * more.y), part, size);
                c += (blend.z > 0.5 ? t : t * t) * (much[x] * much[y]);
            }
        c = max(c, 0.0);
        c = blend.z > 0.5 ? c : ToLinear(sqrt(c));
    }
    return c;
}
float2 Placed(float3 d, float4 to) { float over = 1.0 / max(-d.z, 0.001); return float2(d.x * over * to.x + to.y, d.y * over * to.z + to.w); }
// How much of the picture there is at uv: 1 inside, 0 outside, a pixel's step between.
float Within(float2 uv, float4 part, float2 dx, float2 dy) {
    float2 w = max(abs(dx) + abs(dy), 1e-6), e = min(uv - part.xy, part.zw - uv) / w + 0.5;
    return saturate(e.x) * saturate(e.y);
}

float4 PsUpper(Mid i) : SV_Target {
    // Where this pixel looks, exactly (not from the glass' corners): through a window it is then the very pixel of the picture.
    float2 q = i.pos.xy * ray.xz + ray.yw;
    float3 d = float3(dot(seen0.xyz, float3(q, -1)), dot(seen1.xyz, float3(q, -1)), dot(seen2.xyz, float3(q, -1)));
    float2 g = (i.at.xy - upper.xy) * upperSize.zw;
    float flat_ = blend.x;
    float3 f = float3(dot(flat0.xyz, float3(g, 1)), dot(flat1.xyz, float3(g, 1)), dot(flat2.xyz, float3(g, 1)));
    d = d / max(-d.z, 0.001);
    d = lerp(d, f / max(-f.z, 0.001), flat_);
    float2 u = Placed(float3(dot(own0.xyz, d), dot(own1.xyz, d), dot(own2.xyz, d)), ownPlace);
    float2 w = Placed(float3(dot(left0.xyz, d), dot(left1.xyz, d), dot(left2.xyz, d)), leftPlace);
    float2 ux = ddx(u), uy = ddy(u), wx = ddx(w), wy = ddy(w);
    float3 c = 0.0;
    [branch] if (blend.y < 1.0)
        c = Look_(own, u, ux, uy, ownPart, texels.xy) * Within(u, ownPart, ux, uy) * (1.0 - blend.y);
    [branch] if (blend.y > 0.0)
        c += Look_(left, w, wx, wy, leftPart, texels.zw) * Within(w, leftPart, wx, wy) * blend.y;
    [branch] if (flat_ > 0.0) {
        // A screen: a thin dark rim inside its frame, and the room on its glass.
        float3 v = normalize(eyeAt.xyz - i.at);
        float2 e = (1.0 - abs(g)) * upperSize.xy;
        float in_ = min(min(e.x, e.y), 0.014 - length(max(0.014 - e, 0.0)));   // (its corners are round)
        c *= lerp(1.0, smoothstep(0.0, 0.0035, in_), flat_);
        c += Glass(i.at, normalize(i.normal), v, 0.10) * flat_ + float3(0.0012, 0.0016, 0.0016) * flat_;
    }
    return float4(c * fade.x, 1.0);
}

// ---- The map
float Line(float away, float wide, float pixel) { return saturate((wide - away) / pixel + 0.5) * min(1.0, 2.0 * wide / pixel); }
float Box(float2 p, float2 size) { float2 q = abs(p) - size; return length(max(q, 0.0)) + min(max(q.x, q.y), 0.0); }
float4 PsLower(Mid i) : SV_Target {
    float2 g = (i.at.xy - lower.xy) * lowerSize.w;        // half its height is 1
    float2 most = float2(lowerSize.x * lowerSize.w, 1.0);
    float pixel = max(length(ddx(g)), length(ddy(g)));
    float r = length(g);
    float3 green = float3(0.10, 0.62, 0.26);
    float3 c = float3(0.0030, 0.0085, 0.0060) * (1.25 - 0.5 * r * r * 0.3);
    // the grid and the rings
    float2 cell = abs(frac(g / map.z + 0.5) - 0.5) * map.z;
    c += green * 0.045 * max(Line(cell.x, 0.0015, pixel), Line(cell.y, 0.0015, pixel));
    float ring = abs(frac(r / map.z + 0.5) - 0.5) * map.z;
    float whole = r > 0.5 * map.z ? 1.0 : 0.0;
    c += green * 0.26 * whole * Line(ring, 0.0028, pixel);
    // the sight's field
    float along = g.y, side = abs(g.x) - along * map.w;
    float len = 1.0 / sqrt(1.0 + map.w * map.w);
    float inside = saturate(-side * len / pixel + 0.5) * saturate(along / pixel);
    c += green * inside * 0.035 * saturate(1.0 - r * 0.6);
    c += green * 0.20 * Line(abs(side * len), 0.0018, pixel) * saturate((along - 0.10) * 20.0) * saturate(1.15 - r * 0.8);
    // the own tank from above: its tracks and hull as they stand, the turret and the gun straight ahead
    float2 h = float2(g.x * map.y - g.y * map.x, g.x * map.x + g.y * map.y);
    float hull = Box(h, float2(0.052, 0.090)) - 0.006;
    float track = max(abs(abs(h.x) - 0.050) - 0.013, abs(h.y) - 0.098);
    float nose = max(hull, h.y - 0.075);
    float turret = Box(g - float2(0, -0.012), float2(0.032, 0.040)) - 0.010, gun = Box(g - float2(0, 0.095), float2(0.0065, 0.075));
    float3 pale = float3(0.34, 0.95, 0.52);
    float near_ = saturate(-min(min(hull, track), min(turret, gun)) / pixel + 0.9);
    c = lerp(c, float3(0.004, 0.012, 0.008), near_);
    c += pale * 0.16 * saturate(-track / pixel + 0.5) + pale * 0.10 * saturate(-nose / pixel + 0.5);
    c += pale * 0.42 * Line(abs(hull), 0.0035, pixel);
    c = lerp(c, pale * 0.55, saturate(-min(turret, gun) / pixel + 0.5));
    // the glass
    float2 e = most - abs(g);
    c *= smoothstep(0.0, 0.035, min(e.x, e.y));
    float3 v = normalize(eyeAt.xyz - i.at);
    c += Glass(i.at, normalize(i.normal), v, 0.10) + float3(0.0010, 0.0014, 0.0014);
    return float4(c * fade.x + Noise(i.pos.xy) * (2.0 * sqrt(max(c, 0.0)) + 0.004) / 255.0 * fade.x, 1.0);
}

// ---- What shows outside through thick glass: the vision blocks under the hatch, the sight's eyepiece
// What lies there in a direction: the game's own picture as far as it reaches, beyond it sky and ground in its colours.
float3 Outdoors(float3 d) {
    float3 sky = means.Load(int3(1, 0, 0)).rgb, ground = means.Load(int3(2, 0, 0)).rgb;
    float high = d.y * rsqrt(dot(d, d));
    float3 c = lerp(ground, sky * lerp(1.12, 0.86, saturate(high * 2.0)), smoothstep(-0.05, 0.04, high));
    float3 p = float3(dot(left0.xyz, d), dot(left1.xyz, d), dot(left2.xyz, d));
    [branch] if (p.z < -0.05) {
        // (It is gone before its own edge comes: no line there, whatever the edge shows.)
        float2 u = (Placed(p, leftPlace) - leftPart.xy) / (leftPart.zw - leftPart.xy), e = saturate(min(u, 1.0 - u) / 0.16);
        c = lerp(c, blurred.SampleLevel(smooth, saturate(u), 0).rgb, smoothstep(0.0, 1.0, e.x) * smoothstep(0.0, 1.0, e.y));
    }
    return c;
}
float4 PsBlock(Mid i) : SV_Target {
    float3 n = normalize(i.normal), v = normalize(eyeAt.xyz - i.at), t = normalize(i.tangent), b = cross(n, t);
    // Two mirrors in it: one looks out the way one looks in, only from higher up. Between glass and mirror a dark shaft: its sides are seen at a slant.
    const float deep = 0.055;
    float2 size = i.uv.zw, p = i.uv.xy * size, w = -float2(dot(v, t), dot(v, b)) / 1.5;
    w /= sqrt(max(1.0 - dot(w, w), 0.1));
    float2 to = (size - p * (w < 0.0 ? -1.0 : 1.0)) / max(abs(w), 0.0001);
    float side = min(min(to.x, to.y), 10.0), part = saturate(side / deep);
    float3 sky = means.Load(int3(1, 0, 0)).rgb;
    float3 c = lerp(sky * (0.015 + 0.16 * part * part), Outdoors(-v) * float3(0.74, 0.92, 0.83), saturate((side - deep) / max(fwidth(side), 1e-5) + 0.5));
    float2 e = size - abs(p);
    c *= lerp(0.25, 1.0, smoothstep(0.0, 0.005, min(e.x, e.y))) * glow.x;
    c += shot.rgb * 0.8 + Glass(i.at, n, v, 0.12) * 1.5;
    return float4(Tone(c, i.pos.xy), 1.0);
}
float4 PsEyepiece(Mid i) : SV_Target {
    float3 n = normalize(i.normal), v = normalize(eyeAt.xyz - i.at);
    // A small bright disc deep in the dark glass, there only for who looks straight in.
    float away = length(v - n * dot(v, n));
    float3 sky = means.Load(int3(1, 0, 0)).rgb;
    float3 c = sky * (0.02 + 0.75 * exp(-Sq(away / 0.16)) + 0.10 * exp(-Sq(away / 0.45))) * float3(0.70, 1.0, 0.85) * glow.x;
    float3 r = 2.0 * dot(n, v) * n - v;
    c += float3(0.30, 0.20, 0.55) * (0.05 * saturate(r.y * 0.7 + 0.4)) + shot.rgb * 0.7 + Glass(i.at, n, v, 0.16) * 2.0;
    return float4(Tone(c, i.pos.xy), 1.0);
}
// A lamp's own face, a lit letter, a small screen's picture.
float4 PsLamp(Mid i) : SV_Target {
    float3 c = lerp(float3(1, 1, 1), face.Sample(often, i.uv.xy).rgb, tint.a) * tint.rgb;
    float3 n = normalize(i.normal), v = normalize(eyeAt.xyz - i.at);
    c = c * glow.rgb * lerp(0.75, 1.0, saturate(dot(n, v))) + Glass(i.at, n, v, 0.15) * shine.x;
    return float4(Tone(c, i.pos.xy), 1.0);
}
// A lamp behind its ribbed glass: the bulb shines through the middle and moves behind the ribs as the head moves; the rim is dark. The red one waits.
float4 PsLens(Mid i) : SV_Target {
    float3 n = normalize(i.normal), v = normalize(eyeAt.xyz - i.at), t = normalize(i.tangent), b = cross(n, t);
    float2 g = i.uv.xy;
    float rim = more.z > 0.5 ? 1.0 - dot(g, g) : 2.0 * min(1.0 - abs(g.x), 1.0 - abs(g.y));
    float x = more.z > 0.5 ? length(g) : g.x;
    float rib = sin(x * more.x * 6.2832) * saturate(1.5 - fwidth(x) * more.x * 3.0);
    float2 p = g + float2(dot(v, t), dot(v, b)) * 0.45 + rib * more.y;
    float core = exp(-dot(p, p) * 3.0), on = more.w > 0.5 ? room.w : 1.0;
    float3 c = glow.rgb * (0.22 + 1.35 * core) * (1.0 + 0.22 * rib) + Grey(glow.rgb) * core * core * 0.9;
    if (more.z > 0.5 && more.w < 0.5)      // (the lamp under the roof: as its light is now)
        c *= sqrt(saturate(lamps.rgb));
    c = c * lerp(0.20, 1.0, smoothstep(0.0, 0.30, rim)) * lerp(0.016, 1.0, on);
    c += Glass(i.at, n, v, 0.15);
    return float4(Tone(c, i.pos.xy), 1.0);
}
)";

// The marks on the map: each a small square on the glass with its shape in it.
constexpr char kMark[] = R"(
cbuffer Marks : register(b3) { float4 marks[88]; };    // right and up on the glass (half its height is 1), the turn, the kind
struct Mid {
    float4 pos : SV_Position;
    float2 at : AT;
    nointerpolation float kind : KIND;
};
void Vs(uint corner : SV_VertexID, uint number : SV_InstanceID, out Mid o) {
    float4 m = marks[min(number, 87)];
    float2 q = float2(corner & 1 ? 1 : -1, corner & 2 ? 1 : -1) * (m.w >= 16.0 ? 0.050 : 0.085);
    float2 turned = float2(q.x * cos(m.z) + q.y * sin(m.z), -q.x * sin(m.z) + q.y * cos(m.z));
    o.at = q, o.kind = m.w;
    o.pos = ToScreen(float3(lower.xy + (m.xy + turned) * lowerSize.y, lower.z + 0.0012));
}
float Box(float2 p, float2 size) { float2 q = abs(p) - size; return length(max(q, 0.0)) + min(max(q.x, q.y), 0.0); }
float Stroke(float2 p, float2 a, float2 b) { float2 e = b - a, q = p - a; return length(q - e * saturate(dot(q, e) / dot(e, e))); }
float4 Ps(Mid i) : SV_Target {
    float2 p = i.at;
    float pixel = max(length(ddx(p)), length(ddy(p)));
    uint kind = (uint)(i.kind + 0.5);
    float inside = 0.0, rim = 0.0;
    float3 colour = float3(0.10, 0.62, 0.26);
    if (kind >= 16) {
        // a digit out of seven strokes (17: "1" ... 25: "9", 16: "0"), 26: M
        static const uint strokes[10] = {0x3F, 0x06, 0x5B, 0x4F, 0x66, 0x6D, 0x7D, 0x07, 0x7F, 0x6F};
        const float x = 0.013, y = 0.024;
        float d = 1.0;
        if (kind == 26) {
            d = min(min(Stroke(p, float2(-x, -y), float2(-x, y)), Stroke(p, float2(x, -y), float2(x, y))), min(Stroke(p, float2(-x, y), float2(0, 0.004)), Stroke(p, float2(x, y), float2(0, 0.004))));
        } else {
            uint s = strokes[min(kind - 16, 9)];
            if (s & 1) d = min(d, Stroke(p, float2(-x, y), float2(x, y)));
            if (s & 2) d = min(d, Stroke(p, float2(x, y), float2(x, 0)));
            if (s & 4) d = min(d, Stroke(p, float2(x, 0), float2(x, -y)));
            if (s & 8) d = min(d, Stroke(p, float2(-x, -y), float2(x, -y)));
            if (s & 16) d = min(d, Stroke(p, float2(-x, 0), float2(-x, -y)));
            if (s & 32) d = min(d, Stroke(p, float2(-x, y), float2(-x, 0)));
            if (s & 64) d = min(d, Stroke(p, float2(-x, 0), float2(x, 0)));
        }
        inside = saturate((0.0034 - d) / pixel + 0.5);
        return float4(colour * 0.75 * fade.x, inside);
    }
    // bits 0, 1: whose; bit 2: a vehicle; bit 3: past the map's edge, only the way to it
    uint whose = kind & 3;
    colour = whose == 0 ? float3(0.30, 0.62, 0.95) : whose == 1 ? float3(0.045, 0.24, 1.00) : whose == 2 ? float3(1.00, 0.23, 0.012) : float3(1.00, 0.66, 0.05);
    float d;
    if (whose == 3) {
        d = abs(abs(p.x) + abs(p.y) - 0.036) * 0.7071 - 0.006;
    } else if (kind & 4) {
        // a vehicle: a box with its nose to the front
        float body = Box(p - float2(0, -0.008), float2(0.029, 0.038)) - 0.004;
        float nose = max(abs(p.x) * 0.80 + (p.y - 0.062) * 0.60, 0.030 - p.y);
        d = min(body, nose);
    } else {
        // a man: an arrowhead
        float2 q = float2(abs(p.x), p.y);
        d = max(q.x * 0.894 + (q.y - 0.040) * 0.447, -(q.y + 0.026) + q.x * 0.0);
        d = max(d, -(q.y + 0.014 + (0.012 - q.x * 0.55)));
    }
    inside = saturate(-d / pixel + 0.5), rim = saturate((0.007 - d) / pixel + 0.5);
    float3 c = lerp(float3(0.0, 0.004, 0.003), colour * ((kind & 8) ? 0.55 : 1.0), inside);
    return float4(c * fade.x, rim);
}
)";

// Whole pictures: the outside made small for its colours, and the finished eye into the game's own picture where it can't be copied.
constexpr char kWhole[] = R"(
cbuffer Whole : register(b3) {
    float4 from;                       // the part read: least u, v, its width and height
    float4 step_;                      // xy: a third of the target's pixel in the texture; z: 1: its values are linear light; the means: w: how fast they follow, x: sky's
    float4 region[3];                  // in the small picture, least u, v, most u, v: what the monitor shows of it, the sky, the ground
};
Texture2D picture : register(t0);
struct Mid { float4 pos : SV_Position; float2 uv : UV; };
void Vs(uint id : SV_VertexID, out Mid o) {
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0, 1);
}
float4 PsSmall(Mid i) : SV_Target {
    // Without the game's own signs: thin strokes of green light laid over the picture. They belong on the monitor, not into the glass of the vision blocks.
    // So nine looks into the pixel's own part and eight round it, those hardly counting: what is greener than the least green of them, and not darker (a post
    // before the sky is no sign), is left out, and where a stroke fills the whole part, what's beside it stands in: what is as red, as the strokes hardly are.
    const float2 way[17] = {float2(-1, -1), float2(0, -1), float2(1, -1), float2(-1, 0), float2(0, 0), float2(1, 0), float2(-1, 1), float2(0, 1), float2(1, 1),
                            float2(-9, -3), float2(-3, -9), float2(3, -9), float2(9, -3), float2(9, 3), float2(3, 9), float2(-3, 9), float2(-9, 3)};
    float2 uv = from.xy + i.uv * from.zw;
    float4 look[17];
    float3 light[17], least = float3(0.0, 1.0, 0.0);
    int n;
    [unroll] for (n = 0; n < 17; ++n) {
        float3 t = picture.SampleLevel(smooth, clamp(uv + way[n] * step_.xy, from.xy, from.xy + from.zw), 0).rgb;
        look[n] = float4(step_.z > 0.5 ? t : t * t, 1);
        light[n] = float3(t.g, t.g - max(t.r, t.b), t.r);
        least = light[n].y < least.y ? light[n] : least;
    }
    float4 c = 0.0;
    [unroll] for (n = 0; n < 17; ++n)
        c += look[n] * ((n < 9 ? 1.0 : 0.002 + 0.02 * saturate(1.6 - 4.0 * abs(light[n].z - light[4].z))) *
                        (1.0 - 0.9995 * saturate((light[n].y - least.y) * 24.0 - 0.4) * saturate((light[n].x - least.x) * 12.0 + 1.5)));
    return float4(c.rgb / c.a, 1);
}
float4 PsHalf(Mid i) : SV_Target {
    float3 c = 0.0;
    [unroll] for (int y = 0; y < 2; ++y)
        [unroll] for (int x = 0; x < 2; ++x)
            c += picture.SampleLevel(smooth, i.uv + (float2(x, y) - 0.5) * step_.xy, 0).rgb;
    return float4(c * 0.25, 1);
}
float4 PsMean(Mid i) : SV_Target {
    float4 r = region[min((uint)i.pos.x, 2)];
    float3 c = 0.0;
    [loop] for (int y = 0; y < 16; ++y)
        [loop] for (int x = 0; x < 16; ++x)
            c += min(picture.SampleLevel(smooth, lerp(r.xy, r.zw, (float2(x, y) + 0.5) / 16.0), 0).rgb, i.pos.x < 1.0 ? 1.0 : 0.62);   // (the sun isn't the sky)
    return float4(c / 256.0, i.pos.x < 1.0 ? step_.w : step_.x);
}
Texture2D finished : register(t0);
float4 PsCopy(Mid i) : SV_Target {
    float3 c = finished.Load(int3(i.pos.xy - step_.xy, 0)).rgb;
    return float4(step_.z > 0.5 ? c : ToDisplay(c), 1);
}
)";

}  // namespace cabinshaders
