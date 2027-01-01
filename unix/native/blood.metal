#include <metal_stdlib>
using namespace metal;

struct Bar {

    float2 R; float S; float K;      // picture size in pixels, scale, gooeyness
    float G; float O; float C; float W; // glass 0..1, panel open 0..1, clotted 0..1, height of the wet film
    float4 B[8];                     // blobs: centre, half size. The last one is the panel
    float4 A; float4 F;              // the bead (x, y, radius) and the end of the film behind it
    float4 L;                        // free blood: left and top of its grid, distance of its points, 1 when there is any
    float4 Q;                        // heartbeat: x, seconds, strength, and which liquid it is: 0 blood, 1 ink, 2 mercury, 3 honey, 4 lava, 5 water
    float4 N;                        // neck between bar and panel
    float4 T;                        // the piece drawn out of the bar: x of its foot, the bar's edge, x and y of its tip
    float4 U;                        // how far it is drawn out, then where and how deep the bar sinks
    float4 M;                        // the second panel, which grows out of the first: centre, half size
    float4 H;                        // its root x and y, how far it has grown, and to which side
    float4 J;                        // 1 when the first panel grows like flesh too, 2 when it is a pool above the bar, 3 when it lies between the islands, how round every corner is, the colour, and 1 when it is light
    float4 V;                        // how solid the glass is, and the colour of the album cover; below 0 when there is none
    float4 P;                        // 1 when the bar is at the top: then all of it is mirrored
    float4 X;                        // the soft wallpaper: where the window begins on it, and how much of it a pixel is; 0 when there is none
    float4 B8;                       // the eighth island
    float4 I;                        // a colour of the user's own as what red is multiplied with, and 1 when there is one
    float4 B9;                       // the ninth island
    float4 Y;                        // how many tendrils run down from a panel to islands that form, and the time
    float4 D[7];                     // of each: what was ticked, and where it leaves the panel
    float4 E[7];                     // where it lands, how far it has come, how far its end has followed, and how far the blood in the panel is
    float4 Z;                        // music in the blood: the middle and half the width of its island, how far the swells are on their way, and 1 when they show
    float4 ZA[8];                    // how high they stand, from the middle outwards
    float4 ZB[3];                    // drops thrown off by loud beats: place and radius. The last number of the first is 1 when the swells come from the right
    float4 ZT;                       // the same for the voice, on the island with the microphone
    float4 ZU[8];
    float4 B10;                      // the tenth island
    float4 GT;                       // glass in a colour: what it is multiplied with, and 1 when there is one
    float4 WV[16];                   // how high the surface stands at 64 points along the bar
    float4 WS;                       // where the first of them is, how far apart they are, and 1 while it swings

};

struct VOut {
    float4 pos [[position]];
};

vertex VOut vs(uint i [[vertex_id]]) {
    VOut o;
    o.pos = float4(i == 1 ? 3.0 : -1.0, i == 2 ? 3.0 : -1.0, 0.0, 1.0);
    return o;
}



float box(constant Bar &bar, texture2d<float, access::sample> free_blood, texture2d<float, access::sample> wall, sampler smooth_, float2 p, float4 b, float r) {
    r = min(r, min(b.z, b.w));
    float2 q = abs(p - b.xy) - b.zw + r;
    return length(max(q, 0.0)) + min(max(q.x, q.y), 0.0) - r;
}
float join(constant Bar &bar, texture2d<float, access::sample> free_blood, texture2d<float, access::sample> wall, sampler smooth_, float a, float b, float k) { float h = max(k - abs(a - b), 0.0) / k; return min(a, b) - h * h * k * 0.25; }
float strand(constant Bar &bar, texture2d<float, access::sample> free_blood, texture2d<float, access::sample> wall, sampler smooth_, float2 p, float2 a, float2 b, float ra, float rb, float pinch) {
    float2 d = b - a;
    float h = saturate(dot(p - a, d) / max(dot(d, d), 0.001));
    return length(p - a - d * h) - mix(ra, rb, h) * (1 - pinch * 4 * h * (1 - h));
}
 // One side of a beat, `late` seconds behind the click.
float swell(constant Bar &bar, texture2d<float, access::sample> free_blood, texture2d<float, access::sample> wall, sampler smooth_, float2 p, float late) {
    float t = bar.Q.y - late, w = abs(p.x - bar.Q.x) - t * 950;
    return t > 0 ? exp(-w * w / 5200) * exp(-t * 2.6) : 0;
}
float beat(constant Bar &bar, texture2d<float, access::sample> free_blood, texture2d<float, access::sample> wall, sampler smooth_, float2 p) { return bar.Q.z * (swell(bar, free_blood, wall, smooth_, p, 0) + 0.65 * swell(bar, free_blood, wall, smooth_, p, 0.17)); }
float dice(constant Bar &bar, texture2d<float, access::sample> free_blood, texture2d<float, access::sample> wall, sampler smooth_, float2 p) { return fract(sin(dot(p, float2(127.1, 311.7))) * 43758.5453); }
float noise(constant Bar &bar, texture2d<float, access::sample> free_blood, texture2d<float, access::sample> wall, sampler smooth_, float2 p) {
    float2 i = floor(p), f = p - i;
    f *= f * (3 - 2 * f);
    return mix(mix(dice(bar, free_blood, wall, smooth_, i), dice(bar, free_blood, wall, smooth_, i + float2(1, 0)), f.x), mix(dice(bar, free_blood, wall, smooth_, i + float2(0, 1)), dice(bar, free_blood, wall, smooth_, i + 1), f.x), f.y);
}
 // The second panel grows like flesh: thin fingers creep out to its corners, then it fills in around them.
 // `m` is the full panel (centre, half size), `h` its root, how far it has grown and which way along x. Swapped x and y grow it upwards.
float grown(constant Bar &bar, texture2d<float, access::sample> free_blood, texture2d<float, access::sample> wall, sampler smooth_, float2 p, float4 m, float4 h) {
    float k = h.z, way = h.w, near = m.x - way * m.z;
    float wide = smoothstep(0.22, 0.88, k), high = smoothstep(0.34, 0.97, k), raw = 1 - high;
     // It writhes while it grows, and is still when it is done.
    float2 q = p + raw * 6 * float2(sin(p.y / 19 + k * 9), sin(p.x / 23 - k * 8));
    float2 half_ = float2(m.z * wide, m.w * high), mid = float2(near + way * half_.x, mix(h.y, m.y, high));
    float d = 1e5;
    if (wide > 0.01) d = box(bar, free_blood, wall, smooth_, q, float4(mid, max(half_, 3)), bar.J.y) + (noise(bar, free_blood, wall, smooth_, p / 21 + k * 2) - 0.5) * 26 * raw * wide;
     // The neck stays, so that both remain one body.
    float reach = smoothstep(0, 0.3, k);
    d = join(bar, free_blood, wall, smooth_, d, strand(bar, free_blood, wall, smooth_, q, h.xy, float2(mix(h.x, near + way * 14, reach), h.y), 15 * saturate(k * 6), 11 * reach, 0.35), 16);
    if (raw > 0.01) {
        float creep = smoothstep(0.08, 0.7, k);
        float2 from = float2(mix(h.x, near, reach), h.y);
        for (int i = 0; i < 5; i++) {
            float2 aim = float2(m.x + way * m.z * (i == 0 || i == 4 ? 0.35 : 0.86), m.y + m.w * (i * 0.46 - 0.92));
            float late = saturate(creep * 1.35 - 0.08 * ((i * 2) % 5));
            d = join(bar, free_blood, wall, smooth_, d, strand(bar, free_blood, wall, smooth_, q, from, mix(from, aim, late), 7 * reach, 1.6, 0.3) + 8 * high, 13);
        }
    }
    return d;
}
 // A pool above the bar, `m` when it is full. Streams climb out of the bar's edge at `top`, run together and fill it, and are drawn up into it
 // in the end, so that it floats. Backwards it drains the same way.
float pooled(constant Bar &bar, texture2d<float, access::sample> free_blood, texture2d<float, access::sample> wall, sampler smooth_, float2 p, float4 m, float top, float k) {
    float wide = smoothstep(0.30, 0.84, k), high = smoothstep(0.36, 0.94, k), raw = 1 - smoothstep(0.7, 1, k), leaves = smoothstep(0.60, 0.92, k);
    float2 q = p + raw * float2(5 * sin(p.y / 17 + k * 11), 3 * sin(p.x / 26 - k * 9));
    float2 half_ = max(m.zw * float2(wide, high), 0.5);
    float low = m.y + m.w * 0.55, d = 1e5;
    if (k > 0.3) d = box(bar, free_blood, wall, smooth_, q, float4(m.x, mix(low, m.y, high), half_), mix(60, bar.J.y, smoothstep(0.75, 1, k)));
    for (int i = 0; i < 5; i++) {
        float side = (i - 2) * 0.5, late = 0.05 * ((i * 3) % 5);
        float2 foot = float2(m.x + side * (m.z * 0.9 + 110), top + 7), aim = float2(m.x + side * m.z * 0.5 * wide, low);
        float climbs = smoothstep(late, late + 0.36, k);
        float s = strand(bar, free_blood, wall, smooth_, q, mix(foot, aim, leaves), mix(foot, aim, climbs), mix(9, 3, leaves), 4, 0.35 * climbs);
        d = join(bar, free_blood, wall, smooth_, d, s + 16 * leaves * leaves + 14 * (1 - saturate(k * 12)), 18);
    }
    return d;
}
 // A thin tendril from `a` to `b`, mostly along x. It hangs by `sag`, winds, and has a bead at its tip.
float tendril(constant Bar &bar, texture2d<float, access::sample> free_blood, texture2d<float, access::sample> wall, sampler smooth_, float2 p, float2 a, float2 b, float ra, float rb, float sag, float winds, float phase) {
    float run = b.x - a.x, h = saturate((p.x - a.x) * run / max(run * run, 1.0));
    float axis = mix(a.y, b.y, h) + sag * 4 * h * (1 - h) + winds * sin(h * 8 + phase) * h;
    return (length(p - float2(a.x + run * h, axis)) - mix(ra, rb, saturate(h * 1.6)) - 2.2 * smoothstep(0.82, 1, h)) * 0.8;
}
 // Blood that gathers in the gap between two islands, `m`: tendrils creep out of both, find each other in the middle, and feed a pool that
 // rises until the gap is full. Then they are drawn into it and it lets go. Backwards it drains the same way.
float filled(constant Bar &bar, texture2d<float, access::sample> free_blood, texture2d<float, access::sample> wall, sampler smooth_, float2 p, float4 m, float k) {
    float wide = smoothstep(0.54, 0.86, k), high = smoothstep(0.62, 0.965, k), leaves = smoothstep(0.84, 0.97, k), raw = 1 - smoothstep(0.90, 1, k);
    float ground = m.y + m.w, d = 1e5;
     // Its surface is not at rest while it fills.
    float2 q = p + float2(0, raw * (2.4 * sin(p.x / 19 + k * 17) + 1.5 * sin(p.x / 8.3 - k * 24)) * saturate((ground - 4 - p.y) / 10));
    float2 half_ = float2(max(m.z * wide, 0.5), mix(5, m.w, high));
    if (k > 0.54) d = box(bar, free_blood, wall, smooth_, q, float4(m.x, ground - half_.y, half_), mix(24, bar.J.y, smoothstep(0.90, 1, k)));
    for (int i = 0; i < 8; i++) {
        float way = i < 4 ? -1 : 1, n = i % 4, late = 0.035 * ((i * 5) % 8);
        float reach = smoothstep(0.01 + late * 0.5, 0.26 + late, k);
         // They leave the islands at four heights and end past the middle, so that those of both sides cross.
        float2 from = float2(m.x + way * (m.z + 18), m.y + m.w * (n * 0.52 - 0.76));
        float2 aim = float2(m.x - way * (n * 24 - 20), mix(m.y + m.w * (0.72 - 0.46 * ((i * 3) % 4)), ground - 7, smoothstep(0.56, 0.84, k)));
        from.x = mix(from.x, m.x + way * m.z * 0.7, leaves);
        float s = tendril(bar, free_blood, wall, smooth_, p, from, mix(from, aim, reach), 4.4 - n * 0.4, 1.3 + n * 0.2, 4 * reach * (1 - high), 4.2 * reach * raw, i * 1.7 + k * 7);
        d = join(bar, free_blood, wall, smooth_, d, s + 14 * leaves * leaves + 9 * (1 - saturate(k * 20)), 4.5);
    }
    return d;
}
float3 veins(constant Bar &bar, texture2d<float, access::sample> free_blood, texture2d<float, access::sample> wall, sampler smooth_, float2 p, float4 m, float4 h) {
    float2 w = p / 30 + 1.6 * float2(noise(bar, free_blood, wall, smooth_, p / 41), noise(bar, free_blood, wall, smooth_, p / 37 + 9));
    float vein = pow(saturate(1 - abs(2 * noise(bar, free_blood, wall, smooth_, w) - 1)), 9) + 0.5 * pow(saturate(1 - abs(2 * noise(bar, free_blood, wall, smooth_, w * 2.1 + 5) - 1)), 11);
    float front = length(p - h.xy) / (length(2 * m.zw) + 1);
    float alive = smoothstep(front - 0.05, front + 0.2, h.z * 1.3) * (1 - smoothstep(0.8, 1, h.z));
    return float3(0.42, 0.010, 0.022) * vein * (alive + 0.07);
}
 // The piece drawn out of the bar: a wide foot, a neck that gets thinner the further it goes, and a bead at the tip.
float drawn(constant Bar &bar, texture2d<float, access::sample> free_blood, texture2d<float, access::sample> wall, sampler smooth_, float2 p) {
    float foot = bar.T.y + 8, tall = max(foot - bar.T.w, 1.0), h = saturate((foot - p.y) / tall);
    float axis = mix(bar.T.x, bar.T.z, h * h), low = 1 - h, far = saturate(bar.U.x);
    float neck = mix(9, 2.2, far) + 24 * low * low * low, bead = mix(3, 6.5, far) * smoothstep(0.62, 0.96, h);
    return (length(float2(p.x - axis, p.y - (foot - tall * h))) - neck - bead) * mix(1, 0.75, low);
}
 // Where that blood is after `s` of its way. Under a panel that sits close above the bar there is no room to fall: it drops onto the bar and runs along it.
float2 way(constant Bar &bar, texture2d<float, access::sample> free_blood, texture2d<float, access::sample> wall, sampler smooth_, float2 from, float2 to, float s) {
    float2 bow = float2(from.x, mix(from.y, to.y, 0.55)), fall = mix(mix(from, bow, s), mix(bow, to, s), s);
    float2 ride = float2(mix(from.x, to.x, smoothstep(0.06, 0.94, s)), mix(mix(from.y, bar.T.y - 3, smoothstep(0, 0.10, s)), to.y, smoothstep(0.90, 1, s)));
    return bar.T.y - from.y < 40 ? ride : fall;
}
 // Blood on its way from a panel down to an island that forms. It winds, carries what flows through it, and has a heavy bead at its tip.
float running(constant Bar &bar, texture2d<float, access::sample> free_blood, texture2d<float, access::sample> wall, sampler smooth_, float2 p, float4 d, float4 e, float phase) {
    float2 from = d.zw - float2(0, 6), to = float2(e.x, bar.T.y + 8);
    float s0 = saturate(e.z), s1 = max(saturate(e.y), s0 + 0.001), best = 1e5;
    float2 last = way(bar, free_blood, wall, smooth_, from, to, s0);
    for (int i = 1; i <= 12; i++) {
        float s = mix(s0, s1, i / 12.0);
        float2 next = way(bar, free_blood, wall, smooth_, from, to, s);
        next.x += 5 * sin(s * 9 + phase - bar.Y.y * 5) * s * (1 - s) * 4;
        float2 run = next - last;
        float h = saturate(dot(p - last, run) / max(dot(run, run), 0.001)), at = mix(mix(s0, s1, (i - 1) / 12.0), s, h);
        float thick = mix(6.5, 3.2, smoothstep(0, 0.35, at)) + 5.5 * smoothstep(0.55, 1, at) * smoothstep(0.97, 1, e.y);
         // What pours through makes it swell in places.
        thick += 1.6 * sin(at * 13 - bar.Y.y * 22 + phase) * smoothstep(0.7, 1, e.y);
        best = join(bar, free_blood, wall, smooth_, best, length(p - last - run * h) - max(thick * (1 - 0.75 * e.z), 0.8), 3);
        last = next;
    }
     // The bead, until it has landed.
    float bead = 7.5 * smoothstep(0, 0.2, e.y) * (1 - smoothstep(0.96, 1, e.y));
    if (bead > 0.1) best = join(bar, free_blood, wall, smooth_, best, length((p - last) * float2(1, 0.86)) - bead, 8);
    return best;
}
 // How high the music lifts the surface at `x`, and how steep it is there. Swells begin in the middle and run to both ends, or come in at
 // the right and cross the island.
float wave(constant Bar &bar, texture2d<float, access::sample> free_blood, texture2d<float, access::sample> wall, sampler smooth_, int i, bool voice) { uint n = (uint)clamp(i, 0, 31); return voice ? bar.ZU[n >> 2][n & 3] : bar.ZA[n >> 2][n & 3]; }
float surge(constant Bar &bar, texture2d<float, access::sample> free_blood, texture2d<float, access::sample> wall, sampler smooth_, float x, float4 Zin, bool voice, thread float & steep) {
    float off = x - Zin.x, w = sqrt(off * off + 49), far = abs(off) / Zin.y, gone = far;
     // On a short island fewer of them fit, or they would be thin spikes.
    float fit = clamp(Zin.y / 4.6, 6.0, 28.0), run = fit / Zin.y * off / w, s = (w - 7) / Zin.y * fit;
    bool right = !voice && bar.ZB[0].w > 0.5;
    if (right) { gone = (1 - off / Zin.y) * 0.5; run = -14 / Zin.y; s = gone * 28; }
    s += 1 - Zin.z;
    int i = (int)floor(s);
    float h = s - i, a = wave(bar, free_blood, wall, smooth_, i - 1, voice), b = wave(bar, free_blood, wall, smooth_, i, voice), c = wave(bar, free_blood, wall, smooth_, i + 1, voice), e = wave(bar, free_blood, wall, smooth_, i + 2, voice);
     // From the middle it runs out to nothing long before the corners, or the island gets shoulders.
    float bell = saturate(1 - far * far), ends = right ? smoothstep(1, 0.35, far) * (1 - 0.3 * gone) : bell * bell;
    steep = ((c - a) * 0.5 + h * (a - 2 * b + c) + h * h * 0.5 * (e - 3 * c + 3 * b - a)) * run * ends;
    return ((a + 4 * b + c) + h * (3 * (c - a) + h * (3 * (a - 2 * b + c) + h * (e - 3 * c + 3 * b - a)))) / 6 * ends;
}
 // How much free blood is at `p`, or with `dyed` 1 how much of it came from the island of the music. That is the lower half of the picture.
float loose(constant Bar &bar, texture2d<float, access::sample> free_blood, texture2d<float, access::sample> wall, sampler smooth_, float2 p, float dyed) {
    float2 at = ((p - bar.L.xy) / bar.L.z + 0.5) / float2(512, 96);
    at.y = (clamp(at.y, 0.5 / 96, 95.5 / 96) + dyed) * 0.5;
    return 3.0 * free_blood.sample(smooth_, at).r;
}
 // The surface that swings, at `x`.
float ripple(constant Bar &bar, texture2d<float, access::sample> free_blood, texture2d<float, access::sample> wall, sampler smooth_, float x) {
    float s = clamp((x - bar.WS.x) / bar.WS.y, 0.0, 62.99); uint i = (uint)s; float h = s - i; h *= h * (3 - 2 * h);
    return mix(bar.WV[i >> 2][i & 3], bar.WV[(i + 1) >> 2][(i + 1) & 3], h);
}
 // Distance to the blood, and how much of it is a thin thread or drop.
float field(constant Bar &bar, texture2d<float, access::sample> free_blood, texture2d<float, access::sample> wall, sampler smooth_, float2 p, thread float & thin) {
    float d = 1e5;
    thin = 0;
    for (int i = 0; i < 7; i++) d = min(d, box(bar, free_blood, wall, smooth_, p, bar.B[i], bar.J.y));
    d = min(d, min(box(bar, free_blood, wall, smooth_, p, bar.B8, bar.J.y), min(box(bar, free_blood, wall, smooth_, p, bar.B9, bar.J.y), box(bar, free_blood, wall, smooth_, p, bar.B10, bar.J.y))));
    if (bar.ZT.w > 0.01 && abs(p.x - bar.ZT.x) < bar.ZT.y) {
        float slope, over = d - surge(bar, free_blood, wall, smooth_, p.x, bar.ZT, true, slope);
        over *= mix(1 / sqrt(1 + slope * slope), 1, smoothstep(2, 12, over));
        d = mix(d, over, smoothstep(bar.T.y + 30, bar.T.y + 6, p.y));
    }
    if (bar.Z.w > 0.01 && abs(p.x - bar.Z.x) < bar.Z.y) {
         // Only the upper side moves. On a steep swell the way to the surface is shorter than straight down. Further away its shape is lost.
        float steep, up = d - surge(bar, free_blood, wall, smooth_, p.x, bar.Z, false, steep);
        up *= mix(1 / sqrt(1 + steep * steep), 1, smoothstep(2, 12, up));
        d = mix(d, up, smoothstep(bar.T.y + 30, bar.T.y + 6, p.y));
        for (int m = 0; m < 3; m++) if (bar.ZB[m].z > 0.1) d = join(bar, free_blood, wall, smooth_, d, length((p - bar.ZB[m].xy) * float2(1, 0.84)) - bar.ZB[m].z, 12);
    }
    if (bar.G < 0.99) {
        if (bar.Q.z > 0) d -= 3.6 * beat(bar, free_blood, wall, smooth_, p);
        if (bar.WS.z > 0.5) d -= ripple(bar, free_blood, wall, smooth_, p.x) * smoothstep(bar.T.y + 26, bar.T.y + 6, p.y) * smoothstep(bar.T.y - 26, bar.T.y - 14, p.y) * smoothstep(16, 6, d);
         // Lava is never smooth: lumps stand on it, more of them the longer it has cooled.
        if (bar.Q.w > 3.5 && bar.Q.w < 4.5) d += (noise(bar, free_blood, wall, smooth_, p / 8.5) - 0.42) * (2.2 + 2.6 * bar.C) * smoothstep(-12, -1, d) * smoothstep(14, 4, d) * smoothstep(bar.T.y - 60, bar.T.y - 40, p.y);
         // Blood that was taken is missing: the upper edge sinks there, and a little of the lower one.
        if (abs(bar.U.z) > 0.05) d += bar.U.z * exp(-pow((p.x - bar.U.y) / 52, 2)) * mix(0.25, 1, smoothstep(bar.T.y + 40, bar.T.y + 14, p.y)) * step(p.x, bar.U.y + 160) * step(bar.U.y - 160, p.x);
         // The film lies on the bar between the bead and where it has been.
        if (bar.W > 0.05) {
            float2 a = float2(min(bar.A.x, bar.F.x) , 0), b = float2(max(bar.A.x, bar.F.x), 0);
            float along = max(a.x - p.x, p.x - b.x);
            d -= bar.W * smoothstep(34, -10, along) * step(d, 12);
        }
        d = join(bar, free_blood, wall, smooth_, d, length(p - bar.A.xy) - bar.A.z, bar.K);
        if (bar.T.w < bar.T.y + 6) d = join(bar, free_blood, wall, smooth_, d, drawn(bar, free_blood, wall, smooth_, p), 16);
        if (bar.L.w > 0.5) {
             // How much free blood is here, taken as a distance to its surface.
            float much = loose(bar, free_blood, wall, smooth_, p, 0);
             // Where there is none the surface is far away, or its shadow would lie over everything.
             // Inside it rises like a dome, so that light plays on a drop as it does on the bar.
            float s = much < 0.4 ? mix(60, (0.40 - much) * 11, saturate(much / 0.12)) : -15 * (1 - exp((0.40 - much) * 0.75));
            thin = smoothstep(1, -3, s) * smoothstep(-2, 5, d);
            d = join(bar, free_blood, wall, smooth_, d, s, 14);
        }
    }
    if (bar.O > 0.02) {
        if (bar.J.x > 2.5) d = join(bar, free_blood, wall, smooth_, d, filled(bar, free_blood, wall, smooth_, p, bar.B[7], saturate(bar.O)), mix(14, 2, smoothstep(0.80, 0.98, bar.O)));
        else if (bar.J.x > 1.5) d = join(bar, free_blood, wall, smooth_, d, pooled(bar, free_blood, wall, smooth_, p, bar.B[7], bar.T.y, saturate(bar.O)), 12);
        else if (bar.J.x > 0.5) d = join(bar, free_blood, wall, smooth_, d, grown(bar, free_blood, wall, smooth_, p.yx, bar.B[7].yxwz, float4(bar.N.y, bar.N.x, saturate(bar.O), -1)), 14);
        else {
            d = join(bar, free_blood, wall, smooth_, d, box(bar, free_blood, wall, smooth_, p, bar.B[7], bar.J.y), 14);
            d = join(bar, free_blood, wall, smooth_, d, strand(bar, free_blood, wall, smooth_, p, bar.N.xy, bar.N.zw, 13 * min(bar.O, 1.0), 17 * min(bar.O, 1.0), 0.25), 20);
        }
        if (bar.H.z > 0.005) d = join(bar, free_blood, wall, smooth_, d, grown(bar, free_blood, wall, smooth_, p, bar.M, bar.H), 14);
    }
    for (int n = 0; n < (int)bar.Y.x; n++) {
        if (bar.E[n].y > 0.001 && bar.E[n].z < 0.999 && p.y > bar.D[n].w - 30 && p.y < bar.T.y + 40) {
            float s = running(bar, free_blood, wall, smooth_, p, bar.D[n], bar.E[n], n * 2.1);
            thin = max(thin, smoothstep(1, -3, s) * smoothstep(-2, 5, d));
            d = join(bar, free_blood, wall, smooth_, d, s, 11);
        }
    }
    return d;
}
 // The other liquids. `t` is how deep inside `p` is, `n` the way the surface looks, `u` 1 at the rim and 0 where it is flat, `s` how much it faces
 // the lamp, `dry` how long it was left alone. Gives the colour and how solid it is.
float cracks(constant Bar &bar, texture2d<float, access::sample> free_blood, texture2d<float, access::sample> wall, sampler smooth_, float2 p) {
    float2 w = p + 9 * float2(noise(bar, free_blood, wall, smooth_, p / 13), noise(bar, free_blood, wall, smooth_, p / 13 + 40));
    float a = abs(2 * noise(bar, free_blood, wall, smooth_, w / 24) - 1), b = abs(2 * noise(bar, free_blood, wall, smooth_, w / 11 + 17) - 1);
    return pow(saturate(1 - a), 14) + 0.45 * pow(saturate(1 - b), 16);
}
float4 liquid(constant Bar &bar, texture2d<float, access::sample> free_blood, texture2d<float, access::sample> wall, sampler smooth_, float2 p, float2 screen, float3 n, float t, float u, float s, float thin, float near, float dry, float hit) {
    int kind = (int)(bar.Q.w + 0.5);
    bool day = bar.J.w > 0.5;
    float low = max(dot(n, normalize(float3(0.36, 0.80, 0.45))), 0.0), deep = smoothstep(0.0, 12.0, t);
    float touched = near * saturate(bar.A.z / 24);
    if (kind == 1) {
         // Ink: black, with a sheen of blue and violet where it turns away, and clouds that drift in it.
        float cloud = noise(bar, free_blood, wall, smooth_, p / float2(74, 21) + 1.4 * noise(bar, free_blood, wall, smooth_, p / 33));
        float3 c = mix(float3(0.030, 0.034, 0.060), float3(0.010, 0.011, 0.018), deep) + float3(0.018, 0.022, 0.050) * cloud * deep;
        if (day) c = mix(float3(0.62, 0.65, 0.74), float3(0.925, 0.932, 0.95), smoothstep(0.0, 9.0, t)) - 0.07 * cloud * deep;
        c += mix(float3(0.10, 0.16, 0.46), float3(0.30, 0.10, 0.42), 0.5 + 0.5 * n.x) * u * u * (0.35 + 0.65 * low) * (1 - 0.6 * dry);
        c += float3(0.05, 0.06, 0.16) * (touched + 1.6 * hit);
        c += float3(0.86, 0.92, 1) * pow(s, 260) * mix(0.85, 0.25, dry) + float3(0.30, 0.36, 0.62) * pow(s, 24) * 0.16;
        return float4(c, 0.985);
    }
    if (kind == 2) {
         // Mercury: a mirror. Above is a bright sky, below a dark ground, and in between the horizon.
        float up = -n.y + 0.10 * sin(p.x / 47 + n.x * 3), sky = smoothstep(-0.10, 0.30, up), ground = smoothstep(0.05, -0.75, up);
        float3 flat_ = mix(float3(0.150, 0.160, 0.178), float3(0.112, 0.120, 0.136), smoothstep(bar.T.y, bar.T.y + 48, p.y));
        float3 c = flat_ + float3(0.62, 0.66, 0.71) * sky * saturate(u * 1.5) + float3(0.24, 0.26, 0.30) * ground * u;
        c -= 0.10 * smoothstep(0.35, 0.0, abs(up + 0.18)) * u;
        if (day) c = mix(float3(0.58, 0.61, 0.66), float3(0.865, 0.88, 0.90), smoothstep(0.0, 9.0, t)) + 0.28 * sky * u;
         // Slow bands, as when something shiny is bent a little.
        c *= 1 + (day ? 0.03 : 0.10) * sin(p.x / 61 + 2.2 * noise(bar, free_blood, wall, smooth_, p / 90)) * deep;
        c += 0.07 * touched + 0.14 * hit;
        c += pow(s, 160) * mix(1.0, 0.55, dry) + 0.20 * pow(s, 18);
        return float4(c, 0.985);
    }
    if (kind == 3) {
         // Honey: light goes in at the top and gathers at the bottom, and a few bubbles hang in it.
        float3 c = mix(float3(0.62, 0.31, 0.030), float3(0.225, 0.098, 0.010), smoothstep(0.0, 13.0, t));
        c += float3(0.34, 0.17, 0.02) * low * low * mix(1, 0.35, deep) + float3(0.05, 0.022, 0.001) * noise(bar, free_blood, wall, smooth_, p / float2(90, 26));
        if (day) c = mix(float3(0.93, 0.66, 0.20), float3(0.985, 0.905, 0.70), smoothstep(0.0, 10.0, t));
        float2 cell = floor(p / 46), at = (cell + 0.25 + 0.5 * float2(dice(bar, free_blood, wall, smooth_, cell), dice(bar, free_blood, wall, smooth_, cell + 7))) * 46;
        float size = 1.2 + 2.1 * dice(bar, free_blood, wall, smooth_, cell + 3), b = length(p - at);
        if (dice(bar, free_blood, wall, smooth_, cell + 11) > 0.62 && t > 6) c += float3(0.50, 0.32, 0.10) * (0.55 * smoothstep(1.1, 0, abs(b - size)) + 0.6 * smoothstep(1.4, 0, length(p - at + size * 0.45))) * (day ? 0.3 : 0.6);
        c += float3(0.22, 0.11, 0.01) * (thin + touched * 0.6 + hit);
        c += float3(1, 0.95, 0.80) * pow(s, 120) * 0.85 + float3(1, 0.74, 0.30) * pow(s, 14) * 0.20;
        return float4(c, 0.97);
    }
    if (kind == 4) {
         // Lava: a dark crust that is cracked, and glows through where it was touched. Left alone it cools.
        float heat = saturate(0.30 + 0.85 * touched + 1.3 * hit + 0.2 * thin + 0.55 * u * (1 - dry) - 0.12 * dry);
        float rock = noise(bar, free_blood, wall, smooth_, p / 7) * 0.5 + noise(bar, free_blood, wall, smooth_, p / 2.6) * 0.5, open_ = cracks(bar, free_blood, wall, smooth_, p);
         // The cracks stay at the rim and where the pointer is, or nobody could read what stands on it.
        open_ *= max(smoothstep(15, 3, t), max(0.75 * touched * smoothstep(110, 20, abs(p.x - bar.A.x)) * smoothstep(bar.T.y - 8, bar.T.y + 2, p.y), day ? 0.05 : 0.10));
        float3 crust = float3(0.062, 0.050, 0.047) + 0.040 * rock * float3(1, 0.88, 0.82);
        if (day) crust = float3(0.83, 0.80, 0.78) + 0.09 * rock;
        crust += (day ? 0.06 : 0.09) * pow(s, 9) * (0.4 + rock);
        float glow = saturate(open_ * (0.35 + 1.1 * heat) + pow(saturate(1 - t / 5), 2) * (0.35 + 0.65 * heat) + 0.14 * touched + 0.5 * hit);
         // A lump in the air is glowing rock with dark skin on it, hottest at its rim.
        glow = mix(glow, saturate(0.16 + 0.95 * smoothstep(0.42, 0.68, noise(bar, free_blood, wall, smooth_, p / 3.6)) + 0.35 * u), thin);
         // What is drawn out of it is still hot, and so is the hole it leaves.
        if (bar.T.w < bar.T.y + 6) glow = saturate(glow + 0.85 * smoothstep(3, -4, drawn(bar, free_blood, wall, smooth_, p)) * smoothstep(bar.T.y + 14, bar.T.y - 6, p.y));
        if (abs(bar.U.z) > 0.4) glow = saturate(glow + 0.09 * abs(bar.U.z) * exp(-pow((p.x - bar.U.y) / 30, 2)) * smoothstep(12, 0, t));
        float3 fire = mix(float3(0.52, 0.045, 0.004), float3(1.0, 0.40, 0.045), smoothstep(0.15, 0.75, glow));
        fire = mix(fire, float3(1.0, 0.83, 0.38), smoothstep(0.78, 1.15, glow + 0.2 * heat));
        return float4(mix(crust, fire, smoothstep(0.05, 0.62, glow)) + float3(0.16, 0.030, 0.002) * heat * (day ? 0 : 0.55), 0.985);
    }
     // Water: what is behind it, bent at the rim, with light that dances on the ground. Where a wave stands it is lighter.
    if (bar.WS.z > 0.5) { float lift = ripple(bar, free_blood, wall, smooth_, p.x); p.x += 5 * lift; hit += 0.05 * max(lift, 0.0) * smoothstep(30, 0, t); }
    float2 bend = n.xy * (6 + 26 * u) * bar.S;
    float3 back = bar.X.z > 0 ? wall.sample(smooth_, (screen + bend) * bar.X.zw + bar.X.xy).rgb.rgb : float3(0.10, 0.22, 0.30);
    float net = pow(saturate(1 - abs(2 * noise(bar, free_blood, wall, smooth_, p / 17 + 1.7 * noise(bar, free_blood, wall, smooth_, p / 29)) - 1)), 7) + 0.6 * pow(saturate(1 - abs(2 * noise(bar, free_blood, wall, smooth_, p / 9.5 + 30) - 1)), 9);
    float3 c = mix(back * float3(0.42, 0.74, 0.86), float3(0.018, 0.105, 0.150), mix(0.05, 0.50, deep));
    if (day) c = mix(back, float3(0.86, 0.955, 0.975), mix(0.40, 0.80, deep));
    c += float3(0.10, 0.30, 0.34) * net * deep * (day ? 0.10 : 0.13 + 0.4 * touched + 0.8 * hit);
    c += float3(0.42, 0.72, 0.80) * u * u * (0.18 + 0.55 * low) + 0.10 * thin;
    c += pow(s, 240) + float3(0.70, 0.92, 1) * pow(s, 26) * 0.26;
    return float4(c, bar.X.z > 0 ? 0.985 : 0.88);
}
fragment float4 ps(VOut in [[stage_in]], constant Bar &bar [[buffer(0)]], texture2d<float, access::sample> free_blood [[texture(0)]], texture2d<float, access::sample> wall [[texture(1)]]) {
    sampler smooth_(coord::normalized, address::clamp_to_edge, filter::linear);
    float4 at = in.pos;
    float2 p = at.xy / bar.S;
    if (bar.P.x > 0.5) p.y = bar.R.y / bar.S - p.y;
    float thin, x;
    float d = field(bar, free_blood, wall, smooth_, p, thin);
    if (d > 40) return 0;
    float2 g = float2(field(bar, free_blood, wall, smooth_, p + float2(0.7, 0), x) - field(bar, free_blood, wall, smooth_, p - float2(0.7, 0), x), field(bar, free_blood, wall, smooth_, p + float2(0, 0.7), x) - field(bar, free_blood, wall, smooth_, p - float2(0, 0.7), x)) / 1.4;
    g /= max(length(g), 1.0);
     // The lamp stays above.
    if (bar.P.x > 0.5) g.y = -g.y;
    float t = max(-d, 0.0), u = 1 - min(t / 14, 1.0);
     // The surface is a flat pool with a round edge.
    float3 n = normalize(float3(g * u, sqrt(max(1 - u * u, 0.03))));
     // It is wet where it was touched last, and dries elsewhere.
    float near = exp(-pow((p.x - bar.A.x) / 150, 2)) * saturate(bar.A.z / 24 + 0.6);
    float dry = bar.C * (1 - near);
     // A pool is an even, deep red and darkest at its rim, where the surface turns away. Only thin threads let light through.
    float3 c = mix(float3(0.105, 0.001, 0.004), float3(0.235, 0.004, 0.012), smoothstep(0, 11, t));
    c += float3(0.07, 0.001, 0.003) * saturate(g.y) * u;
    c = mix(c, float3(0.38, 0.006, 0.014), thin * mix(0.7, 0.2, smoothstep(2, 13, t)));
    c += float3(0.10, 0.002, 0.005) * near * saturate(bar.A.z / 24);
    c += float3(0.16, 0.002, 0.006) * beat(bar, free_blood, wall, smooth_, p);
     // Veins run ahead through what is growing. A trace of them stays.
    if (p.y < bar.T.y - 6) {
        if (bar.H.z > 0.005 && (p.x - bar.H.x) * bar.H.w > 0) c += veins(bar, free_blood, wall, smooth_, p, bar.M, bar.H) * smoothstep(1, 7, t);
        else if (bar.J.x > 0.5 && bar.J.x < 1.5 && bar.O > 0.005) c += veins(bar, free_blood, wall, smooth_, p.yx, bar.B[7].yxwz, float4(bar.N.y, bar.N.x, saturate(bar.O), -1)) * smoothstep(1, 7, t);
    }
     // Inside the panel the blood gathers from what was ticked and runs to where it leaves. (fxc lets a loop's name live on: it must not be `n`.)
    for (int w = 0; w < (int)bar.Y.x; w++) {
        float2 a = bar.D[w].xy, r = (bar.D[w].zw - a) * saturate(bar.E[w].w);
        float h = saturate(dot(p - a, r) / max(dot(r, r), 0.001)), off = length(p - a - r * h + float2(4 * sin(p.y / 9 + w), 0));
        c += (float3(0.17, 0.003, 0.009) * exp(-off * off / 190) + float3(0.17, 0.004, 0.012) * exp(-off * off / 22)) * saturate(bar.E[w].w * 5) * (1 - saturate(bar.E[w].z * 1.4)) * step(p.y, bar.D[w].w) * smoothstep(1, 7, t);
    }
    c = mix(c, float3(0.105, 0.012, 0.011) - float3(0.045, 0.005, 0.004) * u, dry * 0.85);
     // One lamp above. A wet surface mirrors it sharply, a clotted one hardly at all.
    float s = max(dot(n, normalize(float3(-0.12, -0.72, 0.9))), 0.0);
    c += float3(1, 0.86, 0.84) * pow(s, 210) * mix(0.80, 0.02, dry);
     // And a dim one from below, as in the fluid on blood-lang.org.
    c += float3(0.42, 0.03, 0.05) * pow(max(dot(n, normalize(float3(0.36, 0.80, 0.45))), 0.0), 14) * (0.22 + 0.5 * thin) * (1 - dry);
    c += float3(0.8, 0.16, 0.16) * pow(s, 22) * mix(0.13, 0.04, dry);
     // Another colour: what is red beyond its grey becomes that one, and the light on it stays white.
    if (bar.I.w > 0.5) c = c.g + max(c.r - c.g, 0.0) * bar.I.rgb;
    else if (bar.J.z > 0.5) c = c.g + max(c.r - c.g, 0.0) * (bar.J.z < 1.5 ? float3(0.10, 0.36, 1.30) : bar.J.z < 2.5 ? float3(0.26, 0.86, 0.06) : float3(0.66, 0.12, 1.15));
    float body = 0.985;
    if (bar.Q.w > 0.5) { float4 other = liquid(bar, free_blood, wall, smooth_, p, at.xy, n, t, u, s, thin, near, dry, beat(bar, free_blood, wall, smooth_, p)); c = other.rgb; body = other.a; }
     // Carry the album colour up the strand from its foot, even when it leans.
     // Fade above the rim near panels so their contents keep the normal tint.
    if (bar.V.y >= 0) {
        float island = smoothstep(5, -7, abs(p.x - bar.B[4].x) - bar.B[4].z);
         // Swells and drops of the music keep the colour too.
        float high = 56 * saturate(bar.Z.w * 4), rim = smoothstep(bar.T.y - 20 - high, bar.T.y - 4 - high, p.y);
        float tint = island * rim;
        if (bar.T.w < bar.T.y + 6) {
            float foot = smoothstep(5, -7, abs(bar.T.x - bar.B[4].x) - bar.B[4].z);
            float strandMask = 1 - smoothstep(1, 12, drawn(bar, free_blood, wall, smooth_, p));
            tint = mix(foot * strandMask, island, rim);
        }
         // What came off takes the colour along, wherever it flies, and other drops do not get it.
        if (bar.L.w > 0.5) {
            float much = loose(bar, free_blood, wall, smooth_, p, 0);
            tint = mix(tint, saturate(loose(bar, free_blood, wall, smooth_, p, 1) / max(much, 0.02)), smoothstep(0.04, 0.30, much) * (1 - island * rim));
        }
        if (bar.Q.w < 0.5) c = mix(c, c.g + max(c.r - c.g, 0.0) * bar.V.yzw * 1.3, 0.9 * tint);
        else c = mix(c, dot(c, float3(0.3, 0.5, 0.2)) * bar.V.yzw * 1.7, 0.6 * tint);
    }
     // By daylight it is pale like plasma, with the colour left at its rim and in thin threads.
    if (bar.J.w > 0.5 && bar.Q.w < 0.5) c = mix(mix(c * 2.3 + 0.10, float3(0.955, 0.895, 0.885) + 0.05 * pow(s, 60), smoothstep(0.5, 8, t)), c * 2.2, 0.85 * thin);
    float3 glass = mix(float3(0.10, 0.13, 0.16), float3(0.045, 0.06, 0.075), smoothstep(0.0, 12.0, t)) + float3(0.55, 0.65, 0.72) * exp(-t * 1.1) * (0.25 + 0.4 * max(-g.y, 0.0));
    if (bar.J.w > 0.5) glass = mix(float3(0.99, 0.995, 1), float3(0.90, 0.925, 0.945), smoothstep(0.0, 12.0, t));
    float clear = mix(0.30, 0.985, bar.V.x);
     // With blur the wallpaper shines through and nothing sharp does. `at` is a place on the screen, also when the bar is at the top.
    if (bar.X.z > 0) { glass = mix(wall.sample(smooth_, at.xy * bar.X.zw + bar.X.xy).rgb.rgb, glass, clear); clear = 0.985; }
    if (bar.GT.w > 0.5) glass = saturate(mix(glass, (dot(glass, float3(0.3, 0.5, 0.2)) + (bar.J.w > 0.5 ? 0 : 0.045)) * bar.GT.rgb, bar.J.w > 0.5 ? 0.32 : 0.75));
    c = mix(c, glass, bar.G);
    float solid = mix(body, clear, bar.G), m = saturate(0.5 - d * bar.S), shade = 0.42 * exp(-max(d, 0.0) / 9);
    return float4(saturate(c) * solid * m, mix(shade, solid, m));
}