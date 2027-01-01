#version 330
uniform vec2 R; uniform float S; uniform float K;
uniform float G; uniform float O; uniform float C; uniform float W;
uniform vec4 B[8];
uniform vec4 A; uniform vec4 F; uniform vec4 L; uniform vec4 Q; uniform vec4 N;
uniform vec4 T; uniform vec4 U; uniform vec4 M; uniform vec4 H; uniform vec4 J;
uniform vec4 V; uniform vec4 P; uniform vec4 X; uniform vec4 B8; uniform vec4 I;
uniform vec4 B9; uniform vec4 Y; uniform vec4 D[7]; uniform vec4 E[7];
uniform vec4 Z; uniform vec4 ZA[8]; uniform vec4 ZB[3]; uniform vec4 ZT; uniform vec4 ZU[8];
uniform vec4 B10; uniform vec4 GT; uniform vec4 WV[16]; uniform vec4 WS;
uniform sampler2D free_blood;
uniform sampler2D wall;
out vec4 frag;


float box(vec2 p, vec4 b, float r) {
    r = min(r, min(b.z, b.w));
    vec2 q = abs(p - b.xy) - b.zw + r;
    return length(max(q, 0)) + min(max(q.x, q.y), 0) - r;
}
float join(float a, float b, float k) { float h = max(k - abs(a - b), 0) / k; return min(a, b) - h * h * k * 0.25; }
float strand(vec2 p, vec2 a, vec2 b, float ra, float rb, float pinch) {
    vec2 d = b - a;
    float h = clamp(dot(p - a, d) / max(dot(d, d), 0.001), 0.0, 1.0);
    return length(p - a - d * h) - mix(ra, rb, h) * (1 - pinch * 4 * h * (1 - h));
}
// One side of a beat, `late` seconds behind the click.
float swell(vec2 p, float late) {
    float t = Q.y - late, w = abs(p.x - Q.x) - t * 950;
    return t > 0 ? exp(-w * w / 5200) * exp(-t * 2.6) : 0;
}
float beat(vec2 p) { return Q.z * (swell(p, 0) + 0.65 * swell(p, 0.17)); }
float dice(vec2 p) { return fract(sin(dot(p, vec2(127.1, 311.7))) * 43758.5453); }
float noise(vec2 p) {
    vec2 i = floor(p), f = p - i;
    f *= f * (3 - 2 * f);
    return mix(mix(dice(i), dice(i + vec2(1, 0)), f.x), mix(dice(i + vec2(0, 1)), dice(i + 1), f.x), f.y);
}
// The second panel grows like flesh: thin fingers creep out to its corners, then it fills in around them.
// `m` is the full panel (centre, half size), `h` its root, how far it has grown and which way along x. Swapped x and y grow it upwards.
float grown(vec2 p, vec4 m, vec4 h) {
    float k = h.z, way = h.w, near = m.x - way * m.z;
    float wide = smoothstep(0.22, 0.88, k), high = smoothstep(0.34, 0.97, k), raw = 1 - high;
    // It writhes while it grows, and is still when it is done.
    vec2 q = p + raw * 6 * vec2(sin(p.y / 19 + k * 9), sin(p.x / 23 - k * 8));
    vec2 half_ = vec2(m.z * wide, m.w * high), mid = vec2(near + way * half_.x, mix(h.y, m.y, high));
    float d = 1e5;
    if (wide > 0.01) d = box(q, vec4(mid, max(half_, 3)), J.y) + (noise(p / 21 + k * 2) - 0.5) * 26 * raw * wide;
    // The neck stays, so that both remain one body.
    float reach = smoothstep(0, 0.3, k);
    d = join(d, strand(q, h.xy, vec2(mix(h.x, near + way * 14, reach), h.y), 15 * clamp(k * 6, 0.0, 1.0), 11 * reach, 0.35), 16);
    if (raw > 0.01) {
        float creep = smoothstep(0.08, 0.7, k);
        vec2 from = vec2(mix(h.x, near, reach), h.y);
        for (int i = 0; i < 5; i++) {
            vec2 aim = vec2(m.x + way * m.z * (i == 0 || i == 4 ? 0.35 : 0.86), m.y + m.w * (i * 0.46 - 0.92));
            float late = clamp(creep * 1.35 - 0.08 * ((i * 2) % 5), 0.0, 1.0);
            d = join(d, strand(q, from, mix(from, aim, late), 7 * reach, 1.6, 0.3) + 8 * high, 13);
        }
    }
    return d;
}
// A pool above the bar, `m` when it is full. Streams climb out of the bar's edge at `top`, run together and fill it, and are drawn up into it
// in the end, so that it floats. Backwards it drains the same way.
float pooled(vec2 p, vec4 m, float top, float k) {
    float wide = smoothstep(0.30, 0.84, k), high = smoothstep(0.36, 0.94, k), raw = 1 - smoothstep(0.7, 1, k), leaves = smoothstep(0.60, 0.92, k);
    vec2 q = p + raw * vec2(5 * sin(p.y / 17 + k * 11), 3 * sin(p.x / 26 - k * 9));
    vec2 half_ = max(m.zw * vec2(wide, high), 0.5);
    float low = m.y + m.w * 0.55, d = 1e5;
    if (k > 0.3) d = box(q, vec4(m.x, mix(low, m.y, high), half_), mix(60, J.y, smoothstep(0.75, 1, k)));
    for (int i = 0; i < 5; i++) {
        float side = (i - 2) * 0.5, late = 0.05 * ((i * 3) % 5);
        vec2 foot = vec2(m.x + side * (m.z * 0.9 + 110), top + 7), aim = vec2(m.x + side * m.z * 0.5 * wide, low);
        float climbs = smoothstep(late, late + 0.36, k);
        float s = strand(q, mix(foot, aim, leaves), mix(foot, aim, climbs), mix(9, 3, leaves), 4, 0.35 * climbs);
        d = join(d, s + 16 * leaves * leaves + 14 * (1 - clamp(k * 12, 0.0, 1.0)), 18);
    }
    return d;
}
// A thin tendril from `a` to `b`, mostly along x. It hangs by `sag`, winds, and has a bead at its tip.
float tendril(vec2 p, vec2 a, vec2 b, float ra, float rb, float sag, float winds, float phase) {
    float run = b.x - a.x, h = clamp((p.x - a.x) * run / max(run * run, 1), 0.0, 1.0);
    float axis = mix(a.y, b.y, h) + sag * 4 * h * (1 - h) + winds * sin(h * 8 + phase) * h;
    return (length(p - vec2(a.x + run * h, axis)) - mix(ra, rb, clamp(h * 1.6, 0.0, 1.0)) - 2.2 * smoothstep(0.82, 1, h)) * 0.8;
}
// Blood that gathers in the gap between two islands, `m`: tendrils creep out of both, find each other in the middle, and feed a pool that
// rises until the gap is full. Then they are drawn into it and it lets go. Backwards it drains the same way.
float filled(vec2 p, vec4 m, float k) {
    float wide = smoothstep(0.54, 0.86, k), high = smoothstep(0.62, 0.965, k), leaves = smoothstep(0.84, 0.97, k), raw = 1 - smoothstep(0.90, 1, k);
    float ground = m.y + m.w, d = 1e5;
    // Its surface is not at rest while it fills.
    vec2 q = p + vec2(0, raw * (2.4 * sin(p.x / 19 + k * 17) + 1.5 * sin(p.x / 8.3 - k * 24)) * clamp((ground - 4 - p.y) / 10, 0.0, 1.0));
    vec2 half_ = vec2(max(m.z * wide, 0.5), mix(5, m.w, high));
    if (k > 0.54) d = box(q, vec4(m.x, ground - half_.y, half_), mix(24, J.y, smoothstep(0.90, 1, k)));
    for (int i = 0; i < 8; i++) {
        float way = i < 4 ? -1 : 1, n = i % 4, late = 0.035 * ((i * 5) % 8);
        float reach = smoothstep(0.01 + late * 0.5, 0.26 + late, k);
        // They leave the islands at four heights and end past the middle, so that those of both sides cross.
        vec2 from = vec2(m.x + way * (m.z + 18), m.y + m.w * (n * 0.52 - 0.76));
        vec2 aim = vec2(m.x - way * (n * 24 - 20), mix(m.y + m.w * (0.72 - 0.46 * ((i * 3) % 4)), ground - 7, smoothstep(0.56, 0.84, k)));
        from.x = mix(from.x, m.x + way * m.z * 0.7, leaves);
        float s = tendril(p, from, mix(from, aim, reach), 4.4 - n * 0.4, 1.3 + n * 0.2, 4 * reach * (1 - high), 4.2 * reach * raw, i * 1.7 + k * 7);
        d = join(d, s + 14 * leaves * leaves + 9 * (1 - clamp(k * 20, 0.0, 1.0)), 4.5);
    }
    return d;
}
vec3 veins(vec2 p, vec4 m, vec4 h) {
    vec2 w = p / 30 + 1.6 * vec2(noise(p / 41), noise(p / 37 + 9));
    float vein = pow(clamp(1 - abs(2 * noise(w) - 1), 0.0, 1.0), 9) + 0.5 * pow(clamp(1 - abs(2 * noise(w * 2.1 + 5) - 1), 0.0, 1.0), 11);
    float front = length(p - h.xy) / (length(2 * m.zw) + 1);
    float alive = smoothstep(front - 0.05, front + 0.2, h.z * 1.3) * (1 - smoothstep(0.8, 1, h.z));
    return vec3(0.42, 0.010, 0.022) * vein * (alive + 0.07);
}
// The piece drawn out of the bar: a wide foot, a neck that gets thinner the further it goes, and a bead at the tip.
float drawn(vec2 p) {
    float foot = T.y + 8, tall = max(foot - T.w, 1), h = clamp((foot - p.y) / tall, 0.0, 1.0);
    float axis = mix(T.x, T.z, h * h), low = 1 - h, far = clamp(U.x, 0.0, 1.0);
    float neck = mix(9, 2.2, far) + 24 * low * low * low, bead = mix(3, 6.5, far) * smoothstep(0.62, 0.96, h);
    return (length(vec2(p.x - axis, p.y - (foot - tall * h))) - neck - bead) * mix(1, 0.75, low);
}
// Where that blood is after `s` of its way. Under a panel that sits close above the bar there is no room to fall: it drops onto the bar and runs along it.
vec2 way(vec2 from, vec2 to, float s) {
    vec2 bow = vec2(from.x, mix(from.y, to.y, 0.55)), fall = mix(mix(from, bow, s), mix(bow, to, s), s);
    vec2 ride = vec2(mix(from.x, to.x, smoothstep(0.06, 0.94, s)), mix(mix(from.y, T.y - 3, smoothstep(0, 0.10, s)), to.y, smoothstep(0.90, 1, s)));
    return T.y - from.y < 40 ? ride : fall;
}
// Blood on its way from a panel down to an island that forms. It winds, carries what flows through it, and has a heavy bead at its tip.
float running(vec2 p, vec4 d, vec4 e, float phase) {
    vec2 from = d.zw - vec2(0, 6), to = vec2(e.x, T.y + 8);
    float s0 = clamp(e.z, 0.0, 1.0), s1 = max(clamp(e.y, 0.0, 1.0), s0 + 0.001), best = 1e5;
    vec2 last = way(from, to, s0);
    for (int i = 1; i <= 12; i++) {
        float s = mix(s0, s1, i / 12.0);
        vec2 next = way(from, to, s);
        next.x += 5 * sin(s * 9 + phase - Y.y * 5) * s * (1 - s) * 4;
        vec2 run = next - last;
        float h = clamp(dot(p - last, run) / max(dot(run, run), 0.001), 0.0, 1.0), at = mix(mix(s0, s1, (i - 1) / 12.0), s, h);
        float thick = mix(6.5, 3.2, smoothstep(0, 0.35, at)) + 5.5 * smoothstep(0.55, 1, at) * smoothstep(0.97, 1, e.y);
        // What pours through makes it swell in places.
        thick += 1.6 * sin(at * 13 - Y.y * 22 + phase) * smoothstep(0.7, 1, e.y);
        best = join(best, length(p - last - run * h) - max(thick * (1 - 0.75 * e.z), 0.8), 3);
        last = next;
    }
    // The bead, until it has landed.
    float bead = 7.5 * smoothstep(0, 0.2, e.y) * (1 - smoothstep(0.96, 1, e.y));
    if (bead > 0.1) best = join(best, length((p - last) * vec2(1, 0.86)) - bead, 8);
    return best;
}
// How high the music lifts the surface at `x`, and how steep it is there. Swells begin in the middle and run to both ends, or come in at
// the right and cross the island.
float lane(vec4 v, uint k) { return k == 0u ? v.x : k == 1u ? v.y : k == 2u ? v.z : v.w; }
float wave(int i, bool voice) { uint n = uint(clamp(i, 0, 31)); return voice ? lane(ZU[n >> 2], n & 3u) : lane(ZA[n >> 2], n & 3u); }
float surge(float x, vec4 Z, bool voice, out float steep) {
    float off = x - Z.x, w = sqrt(off * off + 49), far = abs(off) / Z.y, gone = far;
    // On a short island fewer of them fit, or they would be thin spikes.
    float fit = clamp(Z.y / 4.6, 6, 28), run = fit / Z.y * off / w, s = (w - 7) / Z.y * fit;
    bool right = !voice && ZB[0].w > 0.5;
    if (right) { gone = (1 - off / Z.y) * 0.5; run = -14 / Z.y; s = gone * 28; }
    s += 1 - Z.z;
    int i = int(floor(s));
    float h = s - i, a = wave(i - 1, voice), b = wave(i, voice), c = wave(i + 1, voice), e = wave(i + 2, voice);
    // From the middle it runs out to nothing long before the corners, or the island gets shoulders.
    float bell = clamp(1 - far * far, 0.0, 1.0), ends = right ? smoothstep(1, 0.35, far) * (1 - 0.3 * gone) : bell * bell;
    steep = ((c - a) * 0.5 + h * (a - 2 * b + c) + h * h * 0.5 * (e - 3 * c + 3 * b - a)) * run * ends;
    return ((a + 4 * b + c) + h * (3 * (c - a) + h * (3 * (a - 2 * b + c) + h * (e - 3 * c + 3 * b - a)))) / 6 * ends;
}
// How much free blood is at `p`, or with `dyed` 1 how much of it came from the island of the music. That is the lower half of the picture.
float loose(vec2 p, float dyed) {
    vec2 at = ((p - L.xy) / L.z + 0.5) / vec2(512, 96);
    at.y = (clamp(at.y, 0.5 / 96, 95.5 / 96) + dyed) * 0.5;
    return 3.0 * texture(free_blood, at).r;
}
// The surface that swings, at `x`.
float ripple(float x) {
    float s = clamp((x - WS.x) / WS.y, 0, 62.99); uint i = uint(s); float h = s - i; h *= h * (3 - 2 * h);
    return mix(lane(WV[i >> 2], i & 3u), lane(WV[(i + 1u) >> 2], (i + 1u) & 3u), h);
}
// Distance to the blood, and how much of it is a thin thread or drop.
float field(vec2 p, out float thin) {
    float d = 1e5;
    thin = 0;
    for (int i = 0; i < 7; i++) d = min(d, box(p, B[i], J.y));
    d = min(d, min(box(p, B8, J.y), min(box(p, B9, J.y), box(p, B10, J.y))));
    if (ZT.w > 0.01 && abs(p.x - ZT.x) < ZT.y) {
        float slope, over = d - surge(p.x, ZT, true, slope);
        over *= mix(1 / sqrt(1 + slope * slope), 1, smoothstep(2, 12, over));
        d = mix(d, over, smoothstep(T.y + 30, T.y + 6, p.y));
    }
    if (Z.w > 0.01 && abs(p.x - Z.x) < Z.y) {
        // Only the upper side moves. On a steep swell the way to the surface is shorter than straight down. Further away its shape is lost.
        float steep, up = d - surge(p.x, Z, false, steep);
        up *= mix(1 / sqrt(1 + steep * steep), 1, smoothstep(2, 12, up));
        d = mix(d, up, smoothstep(T.y + 30, T.y + 6, p.y));
        for (int m = 0; m < 3; m++) if (ZB[m].z > 0.1) d = join(d, length((p - ZB[m].xy) * vec2(1, 0.84)) - ZB[m].z, 12);
    }
    if (G < 0.99) {
        if (Q.z > 0) d -= 3.6 * beat(p);
        if (WS.z > 0.5) d -= ripple(p.x) * smoothstep(T.y + 26, T.y + 6, p.y) * smoothstep(T.y - 26, T.y - 14, p.y) * smoothstep(16, 6, d);
        // Lava is never smooth: lumps stand on it, more of them the longer it has cooled.
        if (Q.w > 3.5 && Q.w < 4.5) d += (noise(p / 8.5) - 0.42) * (2.2 + 2.6 * C) * smoothstep(-12, -1, d) * smoothstep(14, 4, d) * smoothstep(T.y - 60, T.y - 40, p.y);
        // Blood that was taken is missing: the upper edge sinks there, and a little of the lower one.
        if (abs(U.z) > 0.05) d += U.z * exp(-pow((p.x - U.y) / 52, 2)) * mix(0.25, 1, smoothstep(T.y + 40, T.y + 14, p.y)) * step(p.x, U.y + 160) * step(U.y - 160, p.x);
        // The film lies on the bar between the bead and where it has been.
        if (W > 0.05) {
            vec2 a = vec2(min(A.x, F.x) , 0), b = vec2(max(A.x, F.x), 0);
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
            float s = much < 0.4 ? mix(60, (0.40 - much) * 11, clamp(much / 0.12, 0.0, 1.0)) : -15 * (1 - exp((0.40 - much) * 0.75));
            thin = smoothstep(1, -3, s) * smoothstep(-2, 5, d);
            d = join(d, s, 14);
        }
    }
    if (O > 0.02) {
        if (J.x > 2.5) d = join(d, filled(p, B[7], clamp(O, 0.0, 1.0)), mix(14, 2, smoothstep(0.80, 0.98, O)));
        else if (J.x > 1.5) d = join(d, pooled(p, B[7], T.y, clamp(O, 0.0, 1.0)), 12);
        else if (J.x > 0.5) d = join(d, grown(p.yx, B[7].yxwz, vec4(N.y, N.x, clamp(O, 0.0, 1.0), -1)), 14);
        else {
            d = join(d, box(p, B[7], J.y), 14);
            d = join(d, strand(p, N.xy, N.zw, 13 * min(O, 1), 17 * min(O, 1), 0.25), 20);
        }
        if (H.z > 0.005) d = join(d, grown(p, M, H), 14);
    }
    for (int n = 0; n < int(Y.x); n++) {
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
float cracks(vec2 p) {
    vec2 w = p + 9 * vec2(noise(p / 13), noise(p / 13 + 40));
    float a = abs(2 * noise(w / 24) - 1), b = abs(2 * noise(w / 11 + 17) - 1);
    return pow(clamp(1 - a, 0.0, 1.0), 14) + 0.45 * pow(clamp(1 - b, 0.0, 1.0), 16);
}
vec4 liquid(vec2 p, vec2 screen, vec3 n, float t, float u, float s, float thin, float near, float dry, float hit) {
    int kind = int(Q.w + 0.5);
    bool day = J.w > 0.5;
    float low = max(dot(n, normalize(vec3(0.36, 0.80, 0.45))), 0), deep = smoothstep(0, 12, t);
    float touched = near * clamp(A.z / 24, 0.0, 1.0);
    if (kind == 1) {
        // Ink: black, with a sheen of blue and violet where it turns away, and clouds that drift in it.
        float cloud = noise(p / vec2(74, 21) + 1.4 * noise(p / 33));
        vec3 c = mix(vec3(0.030, 0.034, 0.060), vec3(0.010, 0.011, 0.018), deep) + vec3(0.018, 0.022, 0.050) * cloud * deep;
        if (day) c = mix(vec3(0.62, 0.65, 0.74), vec3(0.925, 0.932, 0.95), smoothstep(0, 9, t)) - 0.07 * cloud * deep;
        c += mix(vec3(0.10, 0.16, 0.46), vec3(0.30, 0.10, 0.42), 0.5 + 0.5 * n.x) * u * u * (0.35 + 0.65 * low) * (1 - 0.6 * dry);
        c += vec3(0.05, 0.06, 0.16) * (touched + 1.6 * hit);
        c += vec3(0.86, 0.92, 1) * pow(s, 260) * mix(0.85, 0.25, dry) + vec3(0.30, 0.36, 0.62) * pow(s, 24) * 0.16;
        return vec4(c, 0.985);
    }
    if (kind == 2) {
        // Mercury: a mirror. Above is a bright sky, below a dark ground, and in between the horizon.
        float up = -n.y + 0.10 * sin(p.x / 47 + n.x * 3), sky = smoothstep(-0.10, 0.30, up), ground = smoothstep(0.05, -0.75, up);
        vec3 flat_ = mix(vec3(0.150, 0.160, 0.178), vec3(0.112, 0.120, 0.136), smoothstep(T.y, T.y + 48, p.y));
        vec3 c = flat_ + vec3(0.62, 0.66, 0.71) * sky * clamp(u * 1.5, 0.0, 1.0) + vec3(0.24, 0.26, 0.30) * ground * u;
        c -= 0.10 * smoothstep(0.35, 0.0, abs(up + 0.18)) * u;
        if (day) c = mix(vec3(0.58, 0.61, 0.66), vec3(0.865, 0.88, 0.90), smoothstep(0, 9, t)) + 0.28 * sky * u;
        // Slow bands, as when something shiny is bent a little.
        c *= 1 + (day ? 0.03 : 0.10) * sin(p.x / 61 + 2.2 * noise(p / 90)) * deep;
        c += 0.07 * touched + 0.14 * hit;
        c += pow(s, 160) * mix(1.0, 0.55, dry) + 0.20 * pow(s, 18);
        return vec4(c, 0.985);
    }
    if (kind == 3) {
        // Honey: light goes in at the top and gathers at the bottom, and a few bubbles hang in it.
        vec3 c = mix(vec3(0.62, 0.31, 0.030), vec3(0.225, 0.098, 0.010), smoothstep(0, 13, t));
        c += vec3(0.34, 0.17, 0.02) * low * low * mix(1, 0.35, deep) + vec3(0.05, 0.022, 0.001) * noise(p / vec2(90, 26));
        if (day) c = mix(vec3(0.93, 0.66, 0.20), vec3(0.985, 0.905, 0.70), smoothstep(0, 10, t));
        vec2 cell = floor(p / 46), at = (cell + 0.25 + 0.5 * vec2(dice(cell), dice(cell + 7))) * 46;
        float size = 1.2 + 2.1 * dice(cell + 3), b = length(p - at);
        if (dice(cell + 11) > 0.62 && t > 6) c += vec3(0.50, 0.32, 0.10) * (0.55 * smoothstep(1.1, 0, abs(b - size)) + 0.6 * smoothstep(1.4, 0, length(p - at + size * 0.45))) * (day ? 0.3 : 0.6);
        c += vec3(0.22, 0.11, 0.01) * (thin + touched * 0.6 + hit);
        c += vec3(1, 0.95, 0.80) * pow(s, 120) * 0.85 + vec3(1, 0.74, 0.30) * pow(s, 14) * 0.20;
        return vec4(c, 0.97);
    }
    if (kind == 4) {
        // Lava: a dark crust that is cracked, and glows through where it was touched. Left alone it cools.
        float heat = clamp(0.30 + 0.85 * touched + 1.3 * hit + 0.2 * thin + 0.55 * u * (1 - dry) - 0.12 * dry, 0.0, 1.0);
        float rock = noise(p / 7) * 0.5 + noise(p / 2.6) * 0.5, open_ = cracks(p);
        // The cracks stay at the rim and where the pointer is, or nobody could read what stands on it.
        open_ *= max(smoothstep(15, 3, t), max(0.75 * touched * smoothstep(110, 20, abs(p.x - A.x)) * smoothstep(T.y - 8, T.y + 2, p.y), day ? 0.05 : 0.10));
        vec3 crust = vec3(0.062, 0.050, 0.047) + 0.040 * rock * vec3(1, 0.88, 0.82);
        if (day) crust = vec3(0.83, 0.80, 0.78) + 0.09 * rock;
        crust += (day ? 0.06 : 0.09) * pow(s, 9) * (0.4 + rock);
        float glow = clamp(open_ * (0.35 + 1.1 * heat) + pow(clamp(1.0 - t / 5.0, 0.0, 1.0), 2.0) * (0.35 + 0.65 * heat) + 0.14 * touched + 0.5 * hit, 0.0, 1.0);
        // A lump in the air is glowing rock with dark skin on it, hottest at its rim.
        glow = mix(glow, clamp(0.16 + 0.95 * smoothstep(0.42, 0.68, noise(p / 3.6)) + 0.35 * u, 0.0, 1.0), thin);
        // What is drawn out of it is still hot, and so is the hole it leaves.
        if (T.w < T.y + 6) glow = clamp(glow + 0.85 * smoothstep(3, -4, drawn(p)) * smoothstep(T.y + 14, T.y - 6, p.y), 0.0, 1.0);
        if (abs(U.z) > 0.4) glow = clamp(glow + 0.09 * abs(U.z) * exp(-pow((p.x - U.y) / 30, 2)) * smoothstep(12, 0, t), 0.0, 1.0);
        vec3 fire = mix(vec3(0.52, 0.045, 0.004), vec3(1.0, 0.40, 0.045), smoothstep(0.15, 0.75, glow));
        fire = mix(fire, vec3(1.0, 0.83, 0.38), smoothstep(0.78, 1.15, glow + 0.2 * heat));
        return vec4(mix(crust, fire, smoothstep(0.05, 0.62, glow)) + vec3(0.16, 0.030, 0.002) * heat * (day ? 0 : 0.55), 0.985);
    }
    // Water: what is behind it, bent at the rim, with light that dances on the ground. Where a wave stands it is lighter.
    if (WS.z > 0.5) { float lift = ripple(p.x); p.x += 5 * lift; hit += 0.05 * max(lift, 0) * smoothstep(30, 0, t); }
    vec2 bend = n.xy * (6 + 26 * u) * S;
    vec3 back = X.z > 0 ? texture(wall, (screen + bend) * X.zw + X.xy).rgb : vec3(0.10, 0.22, 0.30);
    float net = pow(clamp(1 - abs(2 * noise(p / 17 + 1.7 * noise(p / 29)) - 1), 0.0, 1.0), 7) + 0.6 * pow(clamp(1 - abs(2 * noise(p / 9.5 + 30) - 1), 0.0, 1.0), 9);
    vec3 c = mix(back * vec3(0.42, 0.74, 0.86), vec3(0.018, 0.105, 0.150), mix(0.05, 0.50, deep));
    if (day) c = mix(back, vec3(0.86, 0.955, 0.975), mix(0.40, 0.80, deep));
    c += vec3(0.10, 0.30, 0.34) * net * deep * (day ? 0.10 : 0.13 + 0.4 * touched + 0.8 * hit);
    c += vec3(0.42, 0.72, 0.80) * u * u * (0.18 + 0.55 * low) + 0.10 * thin;
    c += pow(s, 240) + vec3(0.70, 0.92, 1) * pow(s, 26) * 0.26;
    return vec4(c, X.z > 0 ? 0.985 : 0.88);
}
void main() {
    vec4 at = gl_FragCoord;
    vec2 p = at.xy / S;
    if (P.x > 0.5) p.y = R.y / S - p.y;
    float thin, x;
    float d = field(p, thin);
    if (d > 40.0) { frag = vec4(0.0); return; }
    vec2 g = vec2(field(p + vec2(0.7, 0), x) - field(p - vec2(0.7, 0), x), field(p + vec2(0, 0.7), x) - field(p - vec2(0, 0.7), x)) / 1.4;
    g /= max(length(g), 1);
    // The lamp stays above.
    if (P.x > 0.5) g.y = -g.y;
    float t = max(-d, 0), u = 1 - min(t / 14, 1);
    // The surface is a flat pool with a round edge.
    vec3 n = normalize(vec3(g * u, sqrt(max(1 - u * u, 0.03))));
    // It is wet where it was touched last, and dries elsewhere.
    float near = exp(-pow((p.x - A.x) / 150, 2)) * clamp(A.z / 24 + 0.6, 0.0, 1.0);
    float dry = C * (1 - near);
    // A pool is an even, deep red and darkest at its rim, where the surface turns away. Only thin threads let light through.
    vec3 c = mix(vec3(0.105, 0.001, 0.004), vec3(0.235, 0.004, 0.012), smoothstep(0, 11, t));
    c += vec3(0.07, 0.001, 0.003) * clamp(g.y, 0.0, 1.0) * u;
    c = mix(c, vec3(0.38, 0.006, 0.014), thin * mix(0.7, 0.2, smoothstep(2, 13, t)));
    c += vec3(0.10, 0.002, 0.005) * near * clamp(A.z / 24, 0.0, 1.0);
    c += vec3(0.16, 0.002, 0.006) * beat(p);
    // Veins run ahead through what is growing. A trace of them stays.
    if (p.y < T.y - 6) {
        if (H.z > 0.005 && (p.x - H.x) * H.w > 0) c += veins(p, M, H) * smoothstep(1, 7, t);
        else if (J.x > 0.5 && J.x < 1.5 && O > 0.005) c += veins(p.yx, B[7].yxwz, vec4(N.y, N.x, clamp(O, 0.0, 1.0), -1)) * smoothstep(1, 7, t);
    }
    // Inside the panel the blood gathers from what was ticked and runs to where it leaves. (fxc lets a loop's name live on: it must not be `n`.)
    for (int w = 0; w < int(Y.x); w++) {
        vec2 a = D[w].xy, r = (D[w].zw - a) * clamp(E[w].w, 0.0, 1.0);
        float h = clamp(dot(p - a, r) / max(dot(r, r), 0.001), 0.0, 1.0), off = length(p - a - r * h + vec2(4 * sin(p.y / 9 + w), 0));
        c += (vec3(0.17, 0.003, 0.009) * exp(-off * off / 190) + vec3(0.17, 0.004, 0.012) * exp(-off * off / 22)) * clamp(E[w].w * 5, 0.0, 1.0) * (1 - clamp(E[w].z * 1.4, 0.0, 1.0)) * step(p.y, D[w].w) * smoothstep(1, 7, t);
    }
    c = mix(c, vec3(0.105, 0.012, 0.011) - vec3(0.045, 0.005, 0.004) * u, dry * 0.85);
    // One lamp above. A wet surface mirrors it sharply, a clotted one hardly at all.
    float s = max(dot(n, normalize(vec3(-0.12, -0.72, 0.9))), 0);
    c += vec3(1, 0.86, 0.84) * pow(s, 210) * mix(0.80, 0.02, dry);
    // And a dim one from below, as in the fluid on blood-lang.org.
    c += vec3(0.42, 0.03, 0.05) * pow(max(dot(n, normalize(vec3(0.36, 0.80, 0.45))), 0), 14) * (0.22 + 0.5 * thin) * (1 - dry);
    c += vec3(0.8, 0.16, 0.16) * pow(s, 22) * mix(0.13, 0.04, dry);
    // Another colour: what is red beyond its grey becomes that one, and the light on it stays white.
    if (I.w > 0.5) c = c.g + max(c.r - c.g, 0) * I.rgb;
    else if (J.z > 0.5) c = c.g + max(c.r - c.g, 0) * (J.z < 1.5 ? vec3(0.10, 0.36, 1.30) : J.z < 2.5 ? vec3(0.26, 0.86, 0.06) : vec3(0.66, 0.12, 1.15));
    float body = 0.985;
    if (Q.w > 0.5) { vec4 other = liquid(p, at.xy, n, t, u, s, thin, near, dry, beat(p)); c = other.rgb; body = other.a; }
    // Carry the album colour up the strand from its foot, even when it leans.
    // Fade above the rim near panels so their contents keep the normal tint.
    if (V.y >= 0) {
        float island = smoothstep(5, -7, abs(p.x - B[4].x) - B[4].z);
        // Swells and drops of the music keep the colour too.
        float high = 56 * clamp(Z.w * 4, 0.0, 1.0), rim = smoothstep(T.y - 20 - high, T.y - 4 - high, p.y);
        float tint = island * rim;
        if (T.w < T.y + 6) {
            float foot = smoothstep(5, -7, abs(T.x - B[4].x) - B[4].z);
            float strandMask = 1 - smoothstep(1, 12, drawn(p));
            tint = mix(foot * strandMask, island, rim);
        }
        // What came off takes the colour along, wherever it flies, and other drops do not get it.
        if (L.w > 0.5) {
            float much = loose(p, 0);
            tint = mix(tint, clamp(loose(p, 1) / max(much, 0.02), 0.0, 1.0), smoothstep(0.04, 0.30, much) * (1 - island * rim));
        }
        if (Q.w < 0.5) c = mix(c, c.g + max(c.r - c.g, 0) * V.yzw * 1.3, 0.9 * tint);
        else c = mix(c, dot(c, vec3(0.3, 0.5, 0.2)) * V.yzw * 1.7, 0.6 * tint);
    }
    // By daylight it is pale like plasma, with the colour left at its rim and in thin threads.
    if (J.w > 0.5 && Q.w < 0.5) c = mix(mix(c * 2.3 + 0.10, vec3(0.955, 0.895, 0.885) + 0.05 * pow(s, 60), smoothstep(0.5, 8, t)), c * 2.2, 0.85 * thin);
    vec3 glass = mix(vec3(0.10, 0.13, 0.16), vec3(0.045, 0.06, 0.075), smoothstep(0, 12, t)) + vec3(0.55, 0.65, 0.72) * exp(-t * 1.1) * (0.25 + 0.4 * max(-g.y, 0));
    if (J.w > 0.5) glass = mix(vec3(0.99, 0.995, 1), vec3(0.90, 0.925, 0.945), smoothstep(0, 12, t));
    float clear = mix(0.30, 0.985, V.x);
    // With blur the wallpaper shines through and nothing sharp does. `at` is a place on the screen, also when the bar is at the top.
    if (X.z > 0) { glass = mix(texture(wall, at.xy * X.zw + X.xy).rgb, glass, clear); clear = 0.985; }
    if (GT.w > 0.5) glass = clamp(mix(glass, (dot(glass, vec3(0.3, 0.5, 0.2)) + (J.w > 0.5 ? 0 : 0.045)) * GT.rgb, J.w > 0.5 ? 0.32 : 0.75), 0.0, 1.0);
    c = mix(c, glass, G);
    float solid = mix(body, clear, G), m = clamp(0.5 - d * S, 0.0, 1.0), shade = 0.42 * exp(-max(d, 0) / 9);
    frag = vec4(clamp(c, 0.0, 1.0) * solid * m, mix(shade, solid, m));
}