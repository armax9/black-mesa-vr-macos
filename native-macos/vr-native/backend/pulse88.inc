// Imported from Black Mesa VR c29e4ec bmvr_glowtrace.cpp via audit/import88.py
        void Summarise(const std::vector<Row>& rows, double qpcPerMs, long long startQpc, const char* file,FILE *output)
        {
            constexpr float kHyst = 0.03f;
            struct Acc
            {
                int n = 0;
                double sum = 0;
                float mn = 1e9f, mx = -1e9f, rawMn = 1e9f, rawMx = -1e9f;
                float ext = 0;      // last extreme
                int dir = 0;        // +1 rising, -1 falling
                int turns = 0;
                long long firstQpc = 0, lastQpc = 0;
                float pos[3]{};
                bool havePos = false;
            };
            std::map<std::tuple<uintptr_t, int, int>, Acc> glows;
            int presents = 0, published = 0;
            for (const Row& r : rows)
            {
                if (r.kind == 'P') { ++presents; continue; }
                if (r.kind == 'U') { ++published; continue; }
                if(r.kind!='G')continue;
                Acc& a = glows[{ r.handle, r.eye, r.viewId }];
                if (a.n == 0)
                {
                    a.ext = r.shown;
                    a.firstQpc = r.qpc;
                    if (r.havePos)
                    {
                        std::copy(r.pos, r.pos + 3, a.pos);
                        a.havePos = true;
                    }
                }
                ++a.n;
                a.sum += r.shown;
                a.mn = (std::min)(a.mn, r.shown);
                a.mx = (std::max)(a.mx, r.shown);
                a.rawMn = (std::min)(a.rawMn, r.raw);
                a.rawMx = (std::max)(a.rawMx, r.raw);
                a.lastQpc = r.qpc;
                if (a.dir == 0)
                {
                    if (r.shown > a.ext + kHyst) { a.dir = 1; a.ext = r.shown; }
                    else if (r.shown < a.ext - kHyst) { a.dir = -1; a.ext = r.shown; }
                }
                else if (a.dir > 0)
                {
                    if (r.shown > a.ext) a.ext = r.shown;
                    else if (r.shown < a.ext - kHyst) { ++a.turns; a.dir = -1; a.ext = r.shown; }
                }
                else
                {
                    if (r.shown < a.ext) a.ext = r.shown;
                    else if (r.shown > a.ext + kHyst) { ++a.turns; a.dir = 1; a.ext = r.shown; }
                }
            }
            const double durMs = rows.empty() ? 0.0 : (rows.back().qpc - startQpc) / qpcPerMs;
            report(output,"glow trace %s: %.1f s, %zu rows, %d glow keys, projection attempts %.1f/s, xrEndFrame OK %.1f/s",
                file, durMs / 1000.0, rows.size(), static_cast<int>(glows.size()),
                durMs > 0 ? presents * 1000.0 / durMs : 0.0, durMs > 0 ? published * 1000.0 / durMs : 0.0);
            struct Out { float swing; std::string line; };
            std::vector<Out> out;
            for (const auto& [k, a] : glows)
            {
                const double mean = a.sum / a.n;
                if (mean < 0.02 || a.n < 10)
                    continue;
                const double span = (a.lastQpc - a.firstQpc) / qpcPerMs / 1000.0;
                char line[320];
                std::snprintf(line, sizeof(line),
                    "glow trace pulse: handle %08X eye %d view 0x%X pos %s(%.0f %.0f %.0f) samples %d (%.0f/s) shown mean %.2f min %.2f max %.2f raw min %.2f max %.2f turns %d (%.2f pulses/s)",
                    static_cast<unsigned>(std::get<0>(k)), std::get<1>(k), std::get<2>(k), a.havePos ? "" : "? ",
                    a.pos[0], a.pos[1], a.pos[2], a.n, span > 0 ? a.n / span : 0.0, mean, a.mn, a.mx, a.rawMn, a.rawMx,
                    a.turns, span > 0 ? a.turns / 2.0 / span : 0.0);
                out.push_back({ a.mx - a.mn, line });
            }
            std::sort(out.begin(), out.end(), [](const Out& a, const Out& b) { return a.swing > b.swing; });
            for (size_t i = 0; i < out.size() && i < 12; ++i)
                report(output,"%s", out[i].line.c_str());
            if (out.empty())
                report(output,"glow trace pulse: no lit glow in view");
        }
