// The liquid. Every shape is one distance field, so blobs merge and stretch like a real fluid.
cbuffer Bar : register(b0) {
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
Texture2D<float> free_blood : register(t0);
Texture2D<float4> wall : register(t1);
SamplerState smooth_ : register(s0);
float4 vs(uint i : SV_VertexID) : SV_Position { return float4(i == 1 ? 3 : -1, i == 2 ? 3 : -1, 0, 1); }

float box(float2 p, float4 b, float r) {
    r = min(r, min(b.z, b.w));
    float2 q = abs(p - b.xy) - b.zw + r;
    return length(max(q, 0)) + min(max(q.x, q.y), 0) - r;
}
float join(float a, float b, float k) { float h = max(k - abs(a - b), 0) / k; return min(a, b) - h * h * k * 0.25; }
float strand(float2 p, float2 a, float2 b, float ra, float rb, float pinch) {
    float2 d = b - a;
    float h = saturate(dot(p - a, d) / max(dot(d, d), 0.001));
    return length(p - a - d * h) - lerp(ra, rb, h) * (1 - pinch * 4 * h * (1 - h));
}
// One side of a beat, `late` seconds behind the click.
float swell(float2 p, float late) {
    float t = Q.y - late, w = abs(p.x - Q.x) - t * 950;
    return t > 0 ? exp(-w * w / 5200) * exp(-t * 2.6) : 0;
}
float beat(float2 p) { return Q.z * (swell(p, 0) + 0.65 * swell(p, 0.17)); }
float dice(float2 p) { return frac(sin(dot(p, float2(127.1, 311.7))) * 43758.5453); }
float noise(float2 p) {
    float2 i = floor(p), f = p - i;
    f *= f * (3 - 2 * f);
    return lerp(lerp(dice(i), dice(i + float2(1, 0)), f.x), lerp(dice(i + float2(0, 1)), dice(i + 1), f.x), f.y);
}
// The second panel grows like flesh: thin fingers creep out to its corners, then it fills in around them.
// `m` is the full panel (centre, half size), `h` its root, how far it has grown and which way along x. Swapped x and y grow it upwards.
float grown(float2 p, float4 m, float4 h) {
    float k = h.z, way = h.w, near = m.x - way * m.z;
    float wide = smoothstep(0.22, 0.88, k), high = smoothstep(0.34, 0.97, k), raw = 1 - high;
    // It writhes while it grows, and is still when it is done.
    float2 q = p + raw * 6 * float2(sin(p.y / 19 + k * 9), sin(p.x / 23 - k * 8));
    float2 half_ = float2(m.z * wide, m.w * high), mid = float2(near + way * half_.x, lerp(h.y, m.y, high));
    float d = 1e5;
    if (wide > 0.01) d = box(q, float4(mid, max(half_, 3)), J.y) + (noise(p / 21 + k * 2) - 0.5) * 26 * raw * wide;
    // The neck stays, so that both remain one body.
    float reach = smoothstep(0, 0.3, k);
    d = join(d, strand(q, h.xy, float2(lerp(h.x, near + way * 14, reach), h.y), 15 * saturate(k * 6), 11 * reach, 0.35), 16);
    if (raw > 0.01) {
        float creep = smoothstep(0.08, 0.7, k);
        float2 from = float2(lerp(h.x, near, reach), h.y);
        [unroll] for (int i = 0; i < 5; i++) {
            float2 aim = float2(m.x + way * m.z * (i == 0 || i == 4 ? 0.35 : 0.86), m.y + m.w * (i * 0.46 - 0.92));
            float late = saturate(creep * 1.35 - 0.08 * ((i * 2) % 5));
            d = join(d, strand(q, from, lerp(from, aim, late), 7 * reach, 1.6, 0.3) + 8 * high, 13);
        }
    }
    return d;
}
// A pool above the bar, `m` when it is full. Streams climb out of the bar's edge at `top`, run together and fill it, and are drawn up into it
// in the end, so that it floats. Backwards it drains the same way.
float pooled(float2 p, float4 m, float top, float k) {
    float wide = smoothstep(0.30, 0.84, k), high = smoothstep(0.36, 0.94, k), raw = 1 - smoothstep(0.7, 1, k), leaves = smoothstep(0.60, 0.92, k);
    float2 q = p + raw * float2(5 * sin(p.y / 17 + k * 11), 3 * sin(p.x / 26 - k * 9));
    float2 half_ = max(m.zw * float2(wide, high), 0.5);
    float low = m.y + m.w * 0.55, d = 1e5;
    if (k > 0.3) d = box(q, float4(m.x, lerp(low, m.y, high), half_), lerp(60, J.y, smoothstep(0.75, 1, k)));
    [unroll] for (int i = 0; i < 5; i++) {
        float side = (i - 2) * 0.5, late = 0.05 * ((i * 3) % 5);
        float2 foot = float2(m.x + side * (m.z * 0.9 + 110), top + 7), aim = float2(m.x + side * m.z * 0.5 * wide, low);
        float climbs = smoothstep(late, late + 0.36, k);
        float s = strand(q, lerp(foot, aim, leaves), lerp(foot, aim, climbs), lerp(9, 3, leaves), 4, 0.35 * climbs);
        d = join(d, s + 16 * leaves * leaves + 14 * (1 - saturate(k * 12)), 18);
    }
    return d;
}
// A thin tendril from `a` to `b`, mostly along x. It hangs by `sag`, winds, and has a bead at its tip.
float tendril(float2 p, float2 a, float2 b, float ra, float rb, float sag, float winds, float phase) {
    float run = b.x - a.x, h = saturate((p.x - a.x) * run / max(run * run, 1));
    float axis = lerp(a.y, b.y, h) + sag * 4 * h * (1 - h) + winds * sin(h * 8 + phase) * h;
    return (length(p - float2(a.x + run * h, axis)) - lerp(ra, rb, saturate(h * 1.6)) - 2.2 * smoothstep(0.82, 1, h)) * 0.8;
}
// Blood that gathers in the gap between two islands, `m`: tendrils creep out of both, find each other in the middle, and feed a pool that
// rises until the gap is full. Then they are drawn into it and it lets go. Backwards it drains the same way.
float filled(float2 p, float4 m, float k) {
    float wide = smoothstep(0.54, 0.86, k), high = smoothstep(0.62, 0.965, k), leaves = smoothstep(0.84, 0.97, k), raw = 1 - smoothstep(0.90, 1, k);
    float ground = m.y + m.w, d = 1e5;
    // Its surface is not at rest while it fills.
    float2 q = p + float2(0, raw * (2.4 * sin(p.x / 19 + k * 17) + 1.5 * sin(p.x / 8.3 - k * 24)) * saturate((ground - 4 - p.y) / 10));
    float2 half_ = float2(max(m.z * wide, 0.5), lerp(5, m.w, high));
    if (k > 0.54) d = box(q, float4(m.x, ground - half_.y, half_), lerp(24, J.y, smoothstep(0.90, 1, k)));
    [unroll] for (int i = 0; i < 8; i++) {
        float way = i < 4 ? -1 : 1, n = i % 4, late = 0.035 * ((i * 5) % 8);
        float reach = smoothstep(0.01 + late * 0.5, 0.26 + late, k);
        // They leave the islands at four heights and end past the middle, so that those of both sides cross.
        float2 from = float2(m.x + way * (m.z + 18), m.y + m.w * (n * 0.52 - 0.76));
        float2 aim = float2(m.x - way * (n * 24 - 20), lerp(m.y + m.w * (0.72 - 0.46 * ((i * 3) % 4)), ground - 7, smoothstep(0.56, 0.84, k)));
        from.x = lerp(from.x, m.x + way * m.z * 0.7, leaves);
        float s = tendril(p, from, lerp(from, aim, reach), 4.4 - n * 0.4, 1.3 + n * 0.2, 4 * reach * (1 - high), 4.2 * reach * raw, i * 1.7 + k * 7);
        d = join(d, s + 14 * leaves * leaves + 9 * (1 - saturate(k * 20)), 4.5);
    }
    return d;
}
float3 veins(float2 p, float4 m, float4 h) {
    float2 w = p / 30 + 1.6 * float2(noise(p / 41), noise(p / 37 + 9));
    float vein = pow(saturate(1 - abs(2 * noise(w) - 1)), 9) + 0.5 * pow(saturate(1 - abs(2 * noise(w * 2.1 + 5) - 1)), 11);
    float front = length(p - h.xy) / (length(2 * m.zw) + 1);
    float alive = smoothstep(front - 0.05, front + 0.2, h.z * 1.3) * (1 - smoothstep(0.8, 1, h.z));
    return float3(0.42, 0.010, 0.022) * vein * (alive + 0.07);
}
// The piece drawn out of the bar: a wide foot, a neck that gets thinner the further it goes, and a bead at the tip.
float drawn(float2 p) {
    float foot = T.y + 8, tall = max(foot - T.w, 1), h = saturate((foot - p.y) / tall);
    float axis = lerp(T.x, T.z, h * h), low = 1 - h, far = saturate(U.x);
    float neck = lerp(9, 2.2, far) + 24 * low * low * low, bead = lerp(3, 6.5, far) * smoothstep(0.62, 0.96, h);
    return (length(float2(p.x - axis, p.y - (foot - tall * h))) - neck - bead) * lerp(1, 0.75, low);
}
// Where that blood is after `s` of its way. Under a panel that sits close above the bar there is no room to fall: it drops onto the bar and runs along it.
float2 way(float2 from, float2 to, float s) {
    float2 bow = float2(from.x, lerp(from.y, to.y, 0.55)), fall = lerp(lerp(from, bow, s), lerp(bow, to, s), s);
    float2 ride = float2(lerp(from.x, to.x, smoothstep(0.06, 0.94, s)), lerp(lerp(from.y, T.y - 3, smoothstep(0, 0.10, s)), to.y, smoothstep(0.90, 1, s)));
    return T.y - from.y < 40 ? ride : fall;
}
// Blood on its way from a panel down to an island that forms. It winds, carries what flows through it, and has a heavy bead at its tip.
float running(float2 p, float4 d, float4 e, float phase) {
    float2 from = d.zw - float2(0, 6), to = float2(e.x, T.y + 8);
    float s0 = saturate(e.z), s1 = max(saturate(e.y), s0 + 0.001), best = 1e5;
    float2 last = way(from, to, s0);
    [loop] for (int i = 1; i <= 12; i++) {
        float s = lerp(s0, s1, i / 12.0);
        float2 next = way(from, to, s);
        next.x += 5 * sin(s * 9 + phase - Y.y * 5) * s * (1 - s) * 4;
        float2 run = next - last;
        float h = saturate(dot(p - last, run) / max(dot(run, run), 0.001)), at = lerp(lerp(s0, s1, (i - 1) / 12.0), s, h);
        float thick = lerp(6.5, 3.2, smoothstep(0, 0.35, at)) + 5.5 * smoothstep(0.55, 1, at) * smoothstep(0.97, 1, e.y);
        // What pours through makes it swell in places.
        thick += 1.6 * sin(at * 13 - Y.y * 22 + phase) * smoothstep(0.7, 1, e.y);
        best = join(best, length(p - last - run * h) - max(thick * (1 - 0.75 * e.z), 0.8), 3);
        last = next;
    }
    // The bead, until it has landed.
    float bead = 7.5 * smoothstep(0, 0.2, e.y) * (1 - smoothstep(0.96, 1, e.y));
    if (bead > 0.1) best = join(best, length((p - last) * float2(1, 0.86)) - bead, 8);
    return best;
}
// How high the music lifts the surface at `x`, and how steep it is there. Swells begin in the middle and run to both ends, or come in at
// the right and cross the island.
float wave(int i, bool voice) { uint n = (uint)clamp(i, 0, 31); return voice ? ZU[n >> 2][n & 3] : ZA[n >> 2][n & 3]; }
float surge(float x, float4 Z, bool voice, out float steep) {
    float off = x - Z.x, w = sqrt(off * off + 49), far = abs(off) / Z.y, gone = far;
    // On a short island fewer of them fit, or they would be thin spikes.
    float fit = clamp(Z.y / 4.6, 6, 28), run = fit / Z.y * off / w, s = (w - 7) / Z.y * fit;
    bool right = !voice && ZB[0].w > 0.5;
    if (right) { gone = (1 - off / Z.y) * 0.5; run = -14 / Z.y; s = gone * 28; }
    s += 1 - Z.z;
    int i = (int)floor(s);
    float h = s - i, a = wave(i - 1, voice), b = wave(i, voice), c = wave(i + 1, voice), e = wave(i + 2, voice);
    // From the middle it runs out to nothing long before the corners, or the island gets shoulders.
    float bell = saturate(1 - far * far), ends = right ? smoothstep(1, 0.35, far) * (1 - 0.3 * gone) : bell * bell;
    steep = ((c - a) * 0.5 + h * (a - 2 * b + c) + h * h * 0.5 * (e - 3 * c + 3 * b - a)) * run * ends;
    return ((a + 4 * b + c) + h * (3 * (c - a) + h * (3 * (a - 2 * b + c) + h * (e - 3 * c + 3 * b - a)))) / 6 * ends;
}
// How much free blood is at `p`, or with `dyed` 1 how much of it came from the island of the music. That is the lower half of the picture.
float loose(float2 p, float dyed) {
    float2 at = ((p - L.xy) / L.z + 0.5) / float2(512, 96);
    at.y = (clamp(at.y, 0.5 / 96, 95.5 / 96) + dyed) * 0.5;
    return 3 * free_blood.SampleLevel(smooth_, at, 0);
}
// The surface that swings, at `x`.
float ripple(float x) {
    float s = clamp((x - WS.x) / WS.y, 0, 62.99); uint i = (uint)s; float h = s - i; h *= h * (3 - 2 * h);
    return lerp(WV[i >> 2][i & 3], WV[(i + 1) >> 2][(i + 1) & 3], h);
}
// Distance to the blood, and how much of it is a thin thread or drop.
float field(float2 p, out float thin) {
    float d = 1e5;
    thin = 0;
    [unroll] for (int i = 0; i < 7; i++) d = min(d, box(p, B[i], J.y));
    d = min(d, min(box(p, B8, J.y), min(box(p, B9, J.y), box(p, B10, J.y))));
    if (ZT.w > 0.01 && abs(p.x - ZT.x) < ZT.y) {
        float slope, over = d - surge(p.x, ZT, true, slope);
        over *= lerp(1 / sqrt(1 + slope * slope), 1, smoothstep(2, 12, over));
        d = lerp(d, over, smoothstep(T.y + 30, T.y + 6, p.y));
    }
    if (Z.w > 0.01 && abs(p.x - Z.x) < Z.y) {
        // Only the upper side moves. On a steep swell the way to the surface is shorter than straight down. Further away its shape is lost.
        float steep, up = d - surge(p.x, Z, false, steep);
        up *= lerp(1 / sqrt(1 + steep * steep), 1, smoothstep(2, 12, up));
        d = lerp(d, up, smoothstep(T.y + 30, T.y + 6, p.y));
        [unroll] for (int m = 0; m < 3; m++) if (ZB[m].z > 0.1) d = join(d, length((p - ZB[m].xy) * float2(1, 0.84)) - ZB[m].z, 12);
    }
    if (G < 0.99) {
        if (Q.z > 0) d -= 3.6 * beat(p);
        if (WS.z > 0.5) d -= ripple(p.x) * smoothstep(T.y + 26, T.y + 6, p.y) * smoothstep(T.y - 26, T.y - 14, p.y) * smoothstep(16, 6, d);
        // Lava is never smooth: lumps stand on it, more of them the longer it has cooled.
        if (Q.w > 3.5 && Q.w < 4.5) d += (noise(p / 8.5) - 0.42) * (2.2 + 2.6 * C) * smoothstep(-12, -1, d) * smoothstep(14, 4, d) * smoothstep(T.y - 60, T.y - 40, p.y);
        // Blood that was taken is missing: the upper edge sinks there, and a little of the lower one.
        if (abs(U.z) > 0.05) d += U.z * exp(-pow((p.x - U.y) / 52, 2)) * lerp(0.25, 1, smoothstep(T.y + 40, T.y + 14, p.y)) * step(p.x, U.y + 160) * step(U.y - 160, p.x);
        // The film lies on the bar between the bead and where it has been.
        if (W > 0.05) {
            float2 a = float2(min(A.x, F.x) , 0), b = float2(max(A.x, F.x), 0);
            float along = max(a.x - p.x, p.x - b.x);
            d -= W * smoothstep(34, -10, along) * step(d, 12);
        }
        d = join(d, length(p - A.xy) - A.z, K);
        if (T.w < T.y + 6) d = join(d, drawn(p), 16);
        if (L.w > 0.5) {
            // How much free blood is here, taken as a distance to its surface.
            float much = loose(p, 0);
            // Where there is none the surface is far away, or its shadow would lie over everything.
            // Inside it rises like a dome, so that light plays on a drop as it does on the bar.
            float s = much < 0.4 ? lerp(60, (0.40 - much) * 11, saturate(much / 0.12)) : -15 * (1 - exp((0.40 - much) * 0.75));
            thin = smoothstep(1, -3, s) * smoothstep(-2, 5, d);
            d = join(d, s, 14);
        }
    }
    if (O > 0.02) {
        if (J.x > 2.5) d = join(d, filled(p, B[7], saturate(O)), lerp(14, 2, smoothstep(0.80, 0.98, O)));
        else if (J.x > 1.5) d = join(d, pooled(p, B[7], T.y, saturate(O)), 12);
        else if (J.x > 0.5) d = join(d, grown(p.yx, B[7].yxwz, float4(N.y, N.x, saturate(O), -1)), 14);
        else {
            d = join(d, box(p, B[7], J.y), 14);
            d = join(d, strand(p, N.xy, N.zw, 13 * min(O, 1), 17 * min(O, 1), 0.25), 20);
        }
        if (H.z > 0.005) d = join(d, grown(p, M, H), 14);
    }
    [loop] for (int n = 0; n < (int)Y.x; n++) {
        if (E[n].y > 0.001 && E[n].z < 0.999 && p.y > D[n].w - 30 && p.y < T.y + 40) {
            float s = running(p, D[n], E[n], n * 2.1);
            thin = max(thin, smoothstep(1, -3, s) * smoothstep(-2, 5, d));
            d = join(d, s, 11);
        }
    }
    return d;
}
// The other liquids. `t` is how deep inside `p` is, `n` the way the surface looks, `u` 1 at the rim and 0 where it is flat, `s` how much it faces
// the lamp, `dry` how long it was left alone. Gives the colour and how solid it is.
float cracks(float2 p) {
    float2 w = p + 9 * float2(noise(p / 13), noise(p / 13 + 40));
    float a = abs(2 * noise(w / 24) - 1), b = abs(2 * noise(w / 11 + 17) - 1);
    return pow(saturate(1 - a), 14) + 0.45 * pow(saturate(1 - b), 16);
}
float4 liquid(float2 p, float2 screen, float3 n, float t, float u, float s, float thin, float near, float dry, float hit) {
    int kind = (int)(Q.w + 0.5);
    bool day = J.w > 0.5;
    float low = max(dot(n, normalize(float3(0.36, 0.80, 0.45))), 0), deep = smoothstep(0, 12, t);
    float touched = near * saturate(A.z / 24);
    if (kind == 1) {
        // Ink: black, with a sheen of blue and violet where it turns away, and clouds that drift in it.
        float cloud = noise(p / float2(74, 21) + 1.4 * noise(p / 33));
        float3 c = lerp(float3(0.030, 0.034, 0.060), float3(0.010, 0.011, 0.018), deep) + float3(0.018, 0.022, 0.050) * cloud * deep;
        if (day) c = lerp(float3(0.62, 0.65, 0.74), float3(0.925, 0.932, 0.95), smoothstep(0, 9, t)) - 0.07 * cloud * deep;
        c += lerp(float3(0.10, 0.16, 0.46), float3(0.30, 0.10, 0.42), 0.5 + 0.5 * n.x) * u * u * (0.35 + 0.65 * low) * (1 - 0.6 * dry);
        c += float3(0.05, 0.06, 0.16) * (touched + 1.6 * hit);
        c += float3(0.86, 0.92, 1) * pow(s, 260) * lerp(0.85, 0.25, dry) + float3(0.30, 0.36, 0.62) * pow(s, 24) * 0.16;
        return float4(c, 0.985);
    }
    if (kind == 2) {
        // Mercury: a mirror. Above is a bright sky, below a dark ground, and in between the horizon.
        float up = -n.y + 0.10 * sin(p.x / 47 + n.x * 3), sky = smoothstep(-0.10, 0.30, up), ground = smoothstep(0.05, -0.75, up);
        float3 flat_ = lerp(float3(0.150, 0.160, 0.178), float3(0.112, 0.120, 0.136), smoothstep(T.y, T.y + 48, p.y));
        float3 c = flat_ + float3(0.62, 0.66, 0.71) * sky * saturate(u * 1.5) + float3(0.24, 0.26, 0.30) * ground * u;
        c -= 0.10 * smoothstep(0.35, 0.0, abs(up + 0.18)) * u;
        if (day) c = lerp(float3(0.58, 0.61, 0.66), float3(0.865, 0.88, 0.90), smoothstep(0, 9, t)) + 0.28 * sky * u;
        // Slow bands, as when something shiny is bent a little.
        c *= 1 + (day ? 0.03 : 0.10) * sin(p.x / 61 + 2.2 * noise(p / 90)) * deep;
        c += 0.07 * touched + 0.14 * hit;
        c += pow(s, 160) * lerp(1.0, 0.55, dry) + 0.20 * pow(s, 18);
        return float4(c, 0.985);
    }
    if (kind == 3) {
        // Honey: light goes in at the top and gathers at the bottom, and a few bubbles hang in it.
        float3 c = lerp(float3(0.62, 0.31, 0.030), float3(0.225, 0.098, 0.010), smoothstep(0, 13, t));
        c += float3(0.34, 0.17, 0.02) * low * low * lerp(1, 0.35, deep) + float3(0.05, 0.022, 0.001) * noise(p / float2(90, 26));
        if (day) c = lerp(float3(0.93, 0.66, 0.20), float3(0.985, 0.905, 0.70), smoothstep(0, 10, t));
        float2 cell = floor(p / 46), at = (cell + 0.25 + 0.5 * float2(dice(cell), dice(cell + 7))) * 46;
        float size = 1.2 + 2.1 * dice(cell + 3), b = length(p - at);
        if (dice(cell + 11) > 0.62 && t > 6) c += float3(0.50, 0.32, 0.10) * (0.55 * smoothstep(1.1, 0, abs(b - size)) + 0.6 * smoothstep(1.4, 0, length(p - at + size * 0.45))) * (day ? 0.3 : 0.6);
        c += float3(0.22, 0.11, 0.01) * (thin + touched * 0.6 + hit);
        c += float3(1, 0.95, 0.80) * pow(s, 120) * 0.85 + float3(1, 0.74, 0.30) * pow(s, 14) * 0.20;
        return float4(c, 0.97);
    }
    if (kind == 4) {
        // Lava: a dark crust that is cracked, and glows through where it was touched. Left alone it cools.
        float heat = saturate(0.30 + 0.85 * touched + 1.3 * hit + 0.2 * thin + 0.55 * u * (1 - dry) - 0.12 * dry);
        float rock = noise(p / 7) * 0.5 + noise(p / 2.6) * 0.5, open_ = cracks(p);
        // The cracks stay at the rim and where the pointer is, or nobody could read what stands on it.
        open_ *= max(smoothstep(15, 3, t), max(0.75 * touched * smoothstep(110, 20, abs(p.x - A.x)) * smoothstep(T.y - 8, T.y + 2, p.y), day ? 0.05 : 0.10));
        float3 crust = float3(0.062, 0.050, 0.047) + 0.040 * rock * float3(1, 0.88, 0.82);
        if (day) crust = float3(0.83, 0.80, 0.78) + 0.09 * rock;
        crust += (day ? 0.06 : 0.09) * pow(s, 9) * (0.4 + rock);
        float glow = saturate(open_ * (0.35 + 1.1 * heat) + pow(saturate(1 - t / 5), 2) * (0.35 + 0.65 * heat) + 0.14 * touched + 0.5 * hit);
        // A lump in the air is glowing rock with dark skin on it, hottest at its rim.
        glow = lerp(glow, saturate(0.16 + 0.95 * smoothstep(0.42, 0.68, noise(p / 3.6)) + 0.35 * u), thin);
        // What is drawn out of it is still hot, and so is the hole it leaves.
        if (T.w < T.y + 6) glow = saturate(glow + 0.85 * smoothstep(3, -4, drawn(p)) * smoothstep(T.y + 14, T.y - 6, p.y));
        if (abs(U.z) > 0.4) glow = saturate(glow + 0.09 * abs(U.z) * exp(-pow((p.x - U.y) / 30, 2)) * smoothstep(12, 0, t));
        float3 fire = lerp(float3(0.52, 0.045, 0.004), float3(1.0, 0.40, 0.045), smoothstep(0.15, 0.75, glow));
        fire = lerp(fire, float3(1.0, 0.83, 0.38), smoothstep(0.78, 1.15, glow + 0.2 * heat));
        return float4(lerp(crust, fire, smoothstep(0.05, 0.62, glow)) + float3(0.16, 0.030, 0.002) * heat * (day ? 0 : 0.55), 0.985);
    }
    // Water: what is behind it, bent at the rim, with light that dances on the ground. Where a wave stands it is lighter.
    if (WS.z > 0.5) { float lift = ripple(p.x); p.x += 5 * lift; hit += 0.05 * max(lift, 0) * smoothstep(30, 0, t); }
    float2 bend = n.xy * (6 + 26 * u) * S;
    float3 back = X.z > 0 ? wall.SampleLevel(smooth_, (screen + bend) * X.zw + X.xy, 0).rgb : float3(0.10, 0.22, 0.30);
    float net = pow(saturate(1 - abs(2 * noise(p / 17 + 1.7 * noise(p / 29)) - 1)), 7) + 0.6 * pow(saturate(1 - abs(2 * noise(p / 9.5 + 30) - 1)), 9);
    float3 c = lerp(back * float3(0.42, 0.74, 0.86), float3(0.018, 0.105, 0.150), lerp(0.05, 0.50, deep));
    if (day) c = lerp(back, float3(0.86, 0.955, 0.975), lerp(0.40, 0.80, deep));
    c += float3(0.10, 0.30, 0.34) * net * deep * (day ? 0.10 : 0.13 + 0.4 * touched + 0.8 * hit);
    c += float3(0.42, 0.72, 0.80) * u * u * (0.18 + 0.55 * low) + 0.10 * thin;
    c += pow(s, 240) + float3(0.70, 0.92, 1) * pow(s, 26) * 0.26;
    return float4(c, X.z > 0 ? 0.985 : 0.88);
}
float4 ps(float4 at : SV_Position) : SV_Target {
    float2 p = at.xy / S;
    if (P.x > 0.5) p.y = R.y / S - p.y;
    float thin, x;
    float d = field(p, thin);
    if (d > 40) return 0;
    float2 g = float2(field(p + float2(0.7, 0), x) - field(p - float2(0.7, 0), x), field(p + float2(0, 0.7), x) - field(p - float2(0, 0.7), x)) / 1.4;
    g /= max(length(g), 1);
    // The lamp stays above.
    if (P.x > 0.5) g.y = -g.y;
    float t = max(-d, 0), u = 1 - min(t / 14, 1);
    // The surface is a flat pool with a round edge.
    float3 n = normalize(float3(g * u, sqrt(max(1 - u * u, 0.03))));
    // It is wet where it was touched last, and dries elsewhere.
    float near = exp(-pow((p.x - A.x) / 150, 2)) * saturate(A.z / 24 + 0.6);
    float dry = C * (1 - near);
    // A pool is an even, deep red and darkest at its rim, where the surface turns away. Only thin threads let light through.
    float3 c = lerp(float3(0.105, 0.001, 0.004), float3(0.235, 0.004, 0.012), smoothstep(0, 11, t));
    c += float3(0.07, 0.001, 0.003) * saturate(g.y) * u;
    c = lerp(c, float3(0.38, 0.006, 0.014), thin * lerp(0.7, 0.2, smoothstep(2, 13, t)));
    c += float3(0.10, 0.002, 0.005) * near * saturate(A.z / 24);
    c += float3(0.16, 0.002, 0.006) * beat(p);
    // Veins run ahead through what is growing. A trace of them stays.
    if (p.y < T.y - 6) {
        if (H.z > 0.005 && (p.x - H.x) * H.w > 0) c += veins(p, M, H) * smoothstep(1, 7, t);
        else if (J.x > 0.5 && J.x < 1.5 && O > 0.005) c += veins(p.yx, B[7].yxwz, float4(N.y, N.x, saturate(O), -1)) * smoothstep(1, 7, t);
    }
    // Inside the panel the blood gathers from what was ticked and runs to where it leaves. (fxc lets a loop's name live on: it must not be `n`.)
    [loop] for (int w = 0; w < (int)Y.x; w++) {
        float2 a = D[w].xy, r = (D[w].zw - a) * saturate(E[w].w);
        float h = saturate(dot(p - a, r) / max(dot(r, r), 0.001)), off = length(p - a - r * h + float2(4 * sin(p.y / 9 + w), 0));
        c += (float3(0.17, 0.003, 0.009) * exp(-off * off / 190) + float3(0.17, 0.004, 0.012) * exp(-off * off / 22)) * saturate(E[w].w * 5) * (1 - saturate(E[w].z * 1.4)) * step(p.y, D[w].w) * smoothstep(1, 7, t);
    }
    c = lerp(c, float3(0.105, 0.012, 0.011) - float3(0.045, 0.005, 0.004) * u, dry * 0.85);
    // One lamp above. A wet surface mirrors it sharply, a clotted one hardly at all.
    float s = max(dot(n, normalize(float3(-0.12, -0.72, 0.9))), 0);
    c += float3(1, 0.86, 0.84) * pow(s, 210) * lerp(0.80, 0.02, dry);
    // And a dim one from below, as in the fluid on blood-lang.org.
    c += float3(0.42, 0.03, 0.05) * pow(max(dot(n, normalize(float3(0.36, 0.80, 0.45))), 0), 14) * (0.22 + 0.5 * thin) * (1 - dry);
    c += float3(0.8, 0.16, 0.16) * pow(s, 22) * lerp(0.13, 0.04, dry);
    // Another colour: what is red beyond its grey becomes that one, and the light on it stays white.
    if (I.w > 0.5) c = c.g + max(c.r - c.g, 0) * I.rgb;
    else if (J.z > 0.5) c = c.g + max(c.r - c.g, 0) * (J.z < 1.5 ? float3(0.10, 0.36, 1.30) : J.z < 2.5 ? float3(0.26, 0.86, 0.06) : float3(0.66, 0.12, 1.15));
    float body = 0.985;
    if (Q.w > 0.5) { float4 other = liquid(p, at.xy, n, t, u, s, thin, near, dry, beat(p)); c = other.rgb; body = other.a; }
    // Carry the album colour up the strand from its foot, even when it leans.
    // Fade above the rim near panels so their contents keep the normal tint.
    if (V.y >= 0) {
        float island = smoothstep(5, -7, abs(p.x - B[4].x) - B[4].z);
        // Swells and drops of the music keep the colour too.
        float high = 56 * saturate(Z.w * 4), rim = smoothstep(T.y - 20 - high, T.y - 4 - high, p.y);
        float tint = island * rim;
        if (T.w < T.y + 6) {
            float foot = smoothstep(5, -7, abs(T.x - B[4].x) - B[4].z);
            float strandMask = 1 - smoothstep(1, 12, drawn(p));
            tint = lerp(foot * strandMask, island, rim);
        }
        // What came off takes the colour along, wherever it flies, and other drops do not get it.
        if (L.w > 0.5) {
            float much = loose(p, 0);
            tint = lerp(tint, saturate(loose(p, 1) / max(much, 0.02)), smoothstep(0.04, 0.30, much) * (1 - island * rim));
        }
        if (Q.w < 0.5) c = lerp(c, c.g + max(c.r - c.g, 0) * V.yzw * 1.3, 0.9 * tint);
        else c = lerp(c, dot(c, float3(0.3, 0.5, 0.2)) * V.yzw * 1.7, 0.6 * tint);
    }
    // By daylight it is pale like plasma, with the colour left at its rim and in thin threads.
    if (J.w > 0.5 && Q.w < 0.5) c = lerp(lerp(c * 2.3 + 0.10, float3(0.955, 0.895, 0.885) + 0.05 * pow(s, 60), smoothstep(0.5, 8, t)), c * 2.2, 0.85 * thin);
    float3 glass = lerp(float3(0.10, 0.13, 0.16), float3(0.045, 0.06, 0.075), smoothstep(0, 12, t)) + float3(0.55, 0.65, 0.72) * exp(-t * 1.1) * (0.25 + 0.4 * max(-g.y, 0));
    if (J.w > 0.5) glass = lerp(float3(0.99, 0.995, 1), float3(0.90, 0.925, 0.945), smoothstep(0, 12, t));
    float clear = lerp(0.30, 0.985, V.x);
    // With blur the wallpaper shines through and nothing sharp does. `at` is a place on the screen, also when the bar is at the top.
    if (X.z > 0) { glass = lerp(wall.SampleLevel(smooth_, at.xy * X.zw + X.xy, 0).rgb, glass, clear); clear = 0.985; }
    if (GT.w > 0.5) glass = saturate(lerp(glass, (dot(glass, float3(0.3, 0.5, 0.2)) + (J.w > 0.5 ? 0 : 0.045)) * GT.rgb, J.w > 0.5 ? 0.32 : 0.75));
    c = lerp(c, glass, G);
    float solid = lerp(body, clear, G), m = saturate(0.5 - d * S), shade = 0.42 * exp(-max(d, 0) / 9);
    return float4(saturate(c) * solid * m, lerp(shade, solid, m));
}
