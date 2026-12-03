// Rechnet Testsignale durch die C++-Hitze und schreibt das Ergebnis als Rohdaten (double, L dann R).
#include "../Source/HeatDSP.h"
#include <cstdio>
#include <vector>
#include <cstring>
#include <cstdlib>
int main(int argc, char** argv) {
    // Argumente: os circ drive ftype cut res fpan bass treb eCut eDrv lCut lShape mix comp analog out.raw
    if (argc < 18) { std::fprintf(stderr, "zu wenige Argumente\n"); return 1; }
    hitze::HeatDSP d; const double sr = 48000;
    int os = std::atoi(argv[1]);
    d.prepare(sr, 4);
    auto& p = d.p;
    p.circ = std::atoi(argv[2]); p.drive = std::atof(argv[3]); p.ftype = std::atoi(argv[4]); p.cut = std::atof(argv[5]); p.res = std::atof(argv[6]);
    p.fpan = std::atof(argv[7]); p.bass = std::atof(argv[8]); p.treb = std::atof(argv[9]); p.eCut = std::atof(argv[10]); p.eDrv = std::atof(argv[11]);
    p.lCut = std::atof(argv[12]); p.lShape = std::atoi(argv[13]); p.mix = std::atof(argv[14]); p.comp = std::atoi(argv[15]) != 0; p.analog = std::atof(argv[16]);
    if (os != 4) d.setOversampling(os);
    const int N = 24000; std::vector<double> L(N), R(N);
    for (int i = 0; i < N; ++i) { const double t = i / sr; L[i] = 0.3 * std::sin(2 * hitze::kPi * 110 * t) + 0.15 * std::sin(2 * hitze::kPi * 1234.5 * t) * (i % 9000 < 4500 ? 1 : 0.2); R[i] = 0.25 * std::sin(2 * hitze::kPi * 220.3 * t) + 0.1 * std::sin(2 * hitze::kPi * 5000 * t); }
    for (int i = 0; i < N; i += 128) d.process(L.data() + i, R.data() + i, std::min(128, N - i));
    FILE* f = std::fopen(argv[17], "wb"); std::fwrite(L.data(), 8, N, f); std::fwrite(R.data(), 8, N, f); std::fclose(f);
    return 0;
}
