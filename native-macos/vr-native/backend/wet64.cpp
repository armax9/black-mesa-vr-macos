// Generated using audit/import64.py from c29e4ec vr_wet_blood_tex.cpp.
// The worker only reads the archive. Metal resources are created on the main thread.
#include "bmvr_gamefiles.h"
#include "../../bms_osx/public/sourcevr/bmvr_wet64.h"
#include <random>
#include <cmath>
#include <atomic>
#include <thread>
#include <mutex>
namespace {
using bmvr::gamefiles::Bytes;
    struct Source
    {
        const char* name;   // file names: wet_blood_<name>_c / _n
        const char* vtf;    // the game's splat in bms_textures
        float sat, gain;    // colour grade: the alien blood fuller and darker
    };
    constexpr Source kSources[] = {
        { "red", "materials/decals/bms_modelfx_red.vtf", 1.15f, 1.0f },
        { "yellow", "materials/decals/bms_modelfx_yellow.vtf", 2.2f, 0.8f },
        { "slime", "materials/decals/slime_splat_02.vtf", 1.8f, 0.8f },
    };

    struct Img
    {
        int w = 0, h = 0;
        std::vector<float> p;
        Img() = default;
        Img(int w_, int h_, float v = 0.f) : w(w_), h(h_), p(static_cast<size_t>(w_) * h_, v) {}
        float& at(int x, int y) { return p[static_cast<size_t>(y) * w + x]; }
        float at(int x, int y) const { return p[static_cast<size_t>(y) * w + x]; }
    };

    // Gaussian (sigma r, 6r+1 taps), wrapping round the edges, rows then columns.
    Img Blur(const Img& a, int r)
    {
        const int n = 3 * r;
        std::vector<float> k(2 * n + 1);
        float sum = 0.f;
        for (int i = -n; i <= n; ++i)
            sum += k[i + n] = std::exp(-0.5f * (static_cast<float>(i) / r) * (static_cast<float>(i) / r));
        for (float& v : k)
            v /= sum;
        auto wrap = [](int i, int m) { i %= m; return i < 0 ? i + m : i; };
        Img t(a.w, a.h), o(a.w, a.h);
        std::vector<float> line;
        for (int y = 0; y < a.h; ++y)
        {
            line.resize(a.w + 2 * n);
            for (int i = 0; i < a.w + 2 * n; ++i)
                line[i] = a.at(wrap(i - n, a.w), y);
            for (int x = 0; x < a.w; ++x)
            {
                float s = 0.f;
                const float* l = &line[x];
                for (int i = 0; i <= 2 * n; ++i)
                    s += l[i] * k[i];
                t.at(x, y) = s;
            }
        }
        for (int x = 0; x < a.w; ++x)
        {
            line.resize(a.h + 2 * n);
            for (int i = 0; i < a.h + 2 * n; ++i)
                line[i] = t.at(x, wrap(i - n, a.h));
            for (int y = 0; y < a.h; ++y)
            {
                float s = 0.f;
                const float* l = &line[y];
                for (int i = 0; i <= 2 * n; ++i)
                    s += l[i] * k[i];
                o.at(x, y) = s;
            }
        }
        return o;
    }

    // Smooth random field in -1..1.
    Img Noise(int w, int h, int r, unsigned seed)
    {
        std::mt19937 rng(seed);
        std::normal_distribution<float> nd(0.f, 1.f);
        Img g(w, h);
        for (float& v : g.p)
            v = nd(rng);
        g = Blur(g, r);
        float m = 1e-6f;
        for (float v : g.p)
            m = (std::max)(m, std::fabs(v));
        for (float& v : g.p)
            v /= m;
        return g;
    }

    float Clamp01(float v) { return v < 0.f ? 0.f : (v > 1.f ? 1.f : v); }


struct Level { Bytes bits;int side=0,mips=0; };
struct Pair {Level layer[2];};
void pack(Level &out,int w,std::vector<float> &values){
    out.side=w;
    for(;w;w>>=1){
        ++out.mips;
        for(int p=0;p<w*w*4;p++)out.bits.push_back(uint8_t(std::clamp(std::round(values[p]),0.f,255.f)));
        for(int y=0;y<w/2;y++)for(int x=0;x<w/2;x++)for(int c=0;c<4;c++){
            int i=(y*2*w+2*x)*4+c;
            values[(y*(w/2)+x)*4+c]=.25f*(values[i]+values[i+4]+values[i+w*4]+values[i+w*4+4]);
        }
    }
}
    bool Make(const bmvr::gamefiles::Vpk& vpk, const Source& src, std::string& why, Pair &out)
    {
        Bytes blob;
        if (!vpk.Get(src.vtf, blob) || blob.size() < 80)
        {
            why = std::string(src.vtf) + " not in bms_textures";
            return false;
        }
        uint16_t sw = 0, sh = 0;
        int32_t fmt = 0;
        bmvr::gamefiles::Rd(blob, 16, sw);
        bmvr::gamefiles::Rd(blob, 18, sh);
        bmvr::gamefiles::Rd(blob, 52, fmt);
        const size_t top = static_cast<size_t>(sw) * sh;   // DXT5: one byte per pixel
        if (fmt != 15 || sw!=sh || sw>1024 || (sw&(sw-1)) || sw < 16 || sh < 16 || (sw & 3) || (sh & 3) || blob.size() < 80 + top)
        {
            char b[160];
            std::snprintf(b, sizeof(b), "%s is format %d %ux%u, not DXT5 (game update?)", src.vtf, fmt, sw, sh);
            why = b;
            return false;
        }
        // The largest mip is stored last.
        const unsigned char* data = blob.data() + blob.size() - top;
        Img alpha(sw, sh), col[3] = { Img(sw, sh), Img(sw, sh), Img(sw, sh) };
        for (int by = 0; by < sh / 4; ++by)
            for (int bx = 0; bx < sw / 4; ++bx)
            {
                const unsigned char* block = data + (static_cast<size_t>(by) * (sw / 4) + bx) * 16;
                unsigned char a[16], px[16][4];
                bmvr::gamefiles::DecodeDxt5Alpha(block, a);
                bmvr::gamefiles::DecodeDxtColors(block + 8, px, false);   // BGRA
                for (int i = 0; i < 16; ++i)
                {
                    const int x = bx * 4 + (i & 3), y = by * 4 + (i >> 2);
                    alpha.at(x, y) = a[i] / 255.f;
                    for (int c = 0; c < 3; ++c)
                        col[c].at(x, y) = px[i][2 - c];
                }
            }
        // Twice the game's size, smoothed: no DXT blocks, room for finer grain
        // ("looks really low resolution", headset 2026-12-08).
        const int w = sw * 2, h = sh * 2;
        auto up = [&](const Img& s) {
            Img o(w, h);
            for (int y = 0; y < h; ++y)
                for (int x = 0; x < w; ++x)
                    o.at(x, y) = s.at(x / 2, y / 2);
            return Blur(o, 1);
        };
        alpha = up(alpha);
        for (float& v : alpha.p)
            v = Clamp01(v);
        for (Img& c : col)
            c = up(c);
        const int r = (std::max)(1, w / 128);
        const size_t n = alpha.p.size();
        const Img thick = Blur(alpha, r);
        const Img wide3 = Blur(alpha, r * 3);
        const Img wide4 = Blur(alpha, r * 4);
        const Img clotN = Noise(w, h, r * 2, 4), toneN = Noise(w, h, r * 6, 1), grainN = Noise(w, h, 1, 2);
        // Colour: darker where the blood is thick, darker rims where blobs
        // end (as drying blood rings), clotted dark spots, uneven tone and
        // fine grain; graded per type. The whole splat is wet, thin parts too
        // (user, 2026-12-08), the thin parts fainter.
        std::vector<float> c4(n * 4);
        Img lum(w, h);
        for (size_t i = 0; i < n; ++i)
        {
            const float t = thick.p[i];
            const float ring = Clamp01(t * (1.f - wide3.p[i]) * 2.f);
            const float clots = Clamp01((clotN.p[i] - 0.45f) * 4.f) * Clamp01(t * 2.f - 1.f);
            const float tone = 1.f - 0.3f * t - 0.35f * ring - 0.3f * clots + 0.12f * toneN.p[i] + 0.08f * grainN.p[i];
            const float l = (col[0].p[i] + col[1].p[i] + col[2].p[i]) / 3.f;
            lum.p[i] = l / 255.f;
            for (int c = 0; c < 3; ++c)
            {
                const float g = (l + (col[c].p[i] - l) * src.sat) * src.gain * tone;
                c4[i * 4 + c] = g < 0.f ? 0.f : (g > 255.f ? 255.f : g);
            }
            c4[i * 4 + 3] = std::pow(Clamp01(alpha.p[i] * 1.15f), 1.3f) * 255.f;
        }
        pack(out.layer[0],w,c4);
        // Height: drops and rims, plus fine grain where there is blood. Inside
        // a big blob the alpha is flat: the splat's own streaks (its
        // brightness, high-passed) give it relief there.
        const Img lumh = Blur(lum, 1);
        const Img lumLow = Blur(lumh, r * 2);
        const Img g1 = Noise(w, h, 1, 3), g2 = Noise(w, h, 2, 5);
        Img height(w, h);
        for (size_t i = 0; i < n; ++i)
        {
            const float t = thick.p[i];
            const float detail = (lumh.p[i] - lumLow.p[i]) * t;
            height.p[i] = std::pow(t, 1.5f) + 0.5f * wide4.p[i] + 1.5f * detail + 0.025f * g1.p[i] * t + 0.03f * g2.p[i] * t;
        }
        const float strength = w / 64.f;
        std::vector<float> n4(n * 4);
        for (int y = 0; y < h; ++y)
            for (int x = 0; x < w; ++x)
            {
                // Central differences, one-sided at the edges.
                const float gx = x == 0 ? height.at(1, y) - height.at(0, y)
                    : x == w - 1 ? height.at(x, y) - height.at(x - 1, y)
                    : (height.at(x + 1, y) - height.at(x - 1, y)) * 0.5f;
                const float gy = y == 0 ? height.at(x, 1) - height.at(x, 0)
                    : y == h - 1 ? height.at(x, y) - height.at(x, y - 1)
                    : (height.at(x, y + 1) - height.at(x, y - 1)) * 0.5f;
                float v[3] = { -gx * strength, gy * strength, 1.f };
                const float l = std::sqrt(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]);
                const size_t i = static_cast<size_t>(y) * w + x;
                for (int c = 0; c < 3; ++c)
                    n4[i * 4 + c] = (v[c] / l * 0.5f + 0.5f) * 255.f;
                n4[i * 4 + 3] = Clamp01(thick.p[i] * 1.3f) * 255.f;   // reflections where the blood is thick
            }
        pack(out.layer[1],w,n4);
        return true;
    }

struct Worker {
 std::once_flag start;
 std::thread run;
 std::atomic<int> state[3]{{0},{0},{0}};
 Pair pair[3];
 ~Worker(){if(run.joinable())run.join();}
 void build(std::string root)noexcept{
  try {
   bmvr::gamefiles::Vpk archive;std::string why;
   if(archive.Open(std::filesystem::path(root)/"bms_textures_dir.vpk")){
    for(int i=0;i<3;i++)state[i].store(Make(archive,kSources[i],why,pair[i])?1:-1);
    return;
   }
  }catch(...){}
  for(auto &s:state)if(!s.load())s.store(-1);
 }
};
}
extern "C" __attribute__((visibility("default"))) int BMVRWet64(const char *root,int id,int layer,bmvr64::Image *out){
 if(!root||!*root||unsigned(id)>=3||unsigned(layer)>1)return -1;
 static Worker w;
 try {
  std::call_once(w.start,[root]{w.run=std::thread(&Worker::build,&w,std::string(root));});
 } catch(...){return -1;}
 int status=w.state[id].load();
 if(status==1){
  Level &m=w.pair[id].layer[layer];
  if(!out){Bytes().swap(m.bits);return 1;}
  if(m.bits.empty())return -1;
  *out={m.bits.data(),m.side,m.mips,int(m.bits.size())};
 }
 return status;
}
