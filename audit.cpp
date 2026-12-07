#include <algorithm>
#include <array>
#include <cmath>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <locale>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

using Number = long double;
using World = std::array<Number, 6>;
Number parse(const std::string& s) {
    std::istringstream in(s);
    in.imbue(std::locale::classic());
    Number v;
    if (!(in >> v) || !std::isfinite(v)) throw std::runtime_error("expected finite number");
    in >> std::ws;
    if (!in.eof()) throw std::runtime_error("unexpected trailing characters");
    return v;
}
World load(const std::string& path) {
    std::ifstream in(path);
    if (!in) throw std::runtime_error(path + ": cannot open world file");
    World w{};
    std::string line;
    for (auto& x : w) {
        if (!std::getline(in, line)) throw std::runtime_error(path + ": expected six lines");
        try { x = parse(line); }
        catch (const std::exception& e) { throw std::runtime_error(path + ": " + e.what()); }
    }
    while (std::getline(in, line))
        if (line.find_first_not_of(" \t\r") != std::string::npos)
            throw std::runtime_error(path + ": too many lines");
    if (in.bad()) throw std::runtime_error(path + ": I/O failure");
    return w;
}
struct Basis {
    Number a, b, d, e, scale, det;
    explicit Basis(const World& w) {
        scale = std::max({std::fabs(w[0]), std::fabs(w[1]), std::fabs(w[2]), std::fabs(w[3])});
        if (!scale) throw std::runtime_error("zero pixel basis");
        a=w[0]/scale; d=w[1]/scale; b=w[2]/scale; e=w[3]/scale;
        det=a*e-b*d;
        if (std::fabs(det)<1e-15L) throw std::runtime_error("singular or ill-conditioned pixel basis");
    }
    std::array<Number,2> pixel(Number x, Number y) const {
        x/=scale; y/=scale;
        auto col=(e*x-b*y)/det, row=(a*y-d*x)/det;
        if (!std::isfinite(col)||!std::isfinite(row))
            throw std::runtime_error("pixel conversion overflow");
        return {col,row};
    }
};
struct Finding {
    std::string path;
    Number col, row, phase_error, basis_error;
};
int main(int argc,char**argv) {
    try {
        if (argc < 4) throw std::runtime_error("usage: raster-grid-audit TOLERANCE_PIX REF.wld TILE.wld [TILE.wld ...]");
        const Number tol=parse(argv[1]);
        if(tol<0||tol>=0.5L) throw std::runtime_error("tolerance must be in [0, 0.5)");
        const auto ref=load(argv[2]);
        const Basis transform(ref);
        std::vector<Finding> findings;
        for(int i=3;i<argc;++i) {
            auto w=load(argv[i]);
            static_cast<void>(Basis(w)); // Invalid inputs abort rather than look like clean misalignment.
            auto origin=transform.pixel(w[4]-ref[4],w[5]-ref[5]);
            auto col=transform.pixel(w[0]-ref[0],w[1]-ref[1]);
            auto row=transform.pixel(w[2]-ref[2],w[3]-ref[3]);
            auto phase=std::max(std::fabs(origin[0]-std::round(origin[0])),std::fabs(origin[1]-std::round(origin[1])));
            auto basis=std::max({std::fabs(col[0]),std::fabs(col[1]),std::fabs(row[0]),std::fabs(row[1])});
            findings.push_back({argv[i],origin[0],origin[1],phase,basis});
        }
        bool problems=false;
        for(const auto &f:findings) {
            bool lattice=f.phase_error>tol, basis=f.basis_error>tol;
            problems|=lattice||basis;
            std::cout<<std::quoted(f.path)<<": "<<(basis?(lattice?"basis-and-origin-mismatch":"basis-mismatch"):(lattice?"off-grid-origin":"aligned"))
                     <<std::setprecision(15)<<" col="<<f.col<<" row="<<f.row
                     <<" origin_error_px="<<f.phase_error<<" basis_error_px="<<f.basis_error<<'\n';
        }
        return problems?1:0;
    } catch(const std::exception &e) {
        std::cerr<<"error: "<<e.what()<<'\n';
        return 2;
    }
}
