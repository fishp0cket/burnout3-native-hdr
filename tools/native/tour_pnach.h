#pragma once
#include "b3host/tour03.h"
#include <bit>
#include <cstdio>
#include <fstream>
#include <charconv>
#include <string>
#include <cmath>

namespace b3tour {
// Convert supported EE data edits to bounded, replayable event options. No arbitrary writes.
inline bool parse(std::istream& input, Word& out) {
    std::string line;
    Word result=0;
    constexpr char prefix[]="patch=1,EE,";
    unsigned lines=0;
    while(std::getline(input,line)) {
        if(++lines>64 || line.size()>256) return false;
        auto comment=line.find("//");
        if(comment!=std::string::npos) line.resize(comment);
        while(!line.empty() && (line.back()=='\r'||line.back()==' '||line.back()=='\t')) line.pop_back();
        if(line.empty() || line.starts_with("gametitle=") || line.starts_with("comment=")) continue;
        if(!line.starts_with(prefix)||line.size()!=33||line.substr(19,6)!=",word,") return false;
        auto hex=[&](int i,unsigned& v){
            auto s=line.data()+i;
            auto e=std::from_chars(s,s+8,v,16);
            return e.ec==std::errc{} && e.ptr==s+8;
        };
        unsigned addr,bits;
        if(!hex(11,addr)||!hex(25,bits)) return false;
        float v=std::bit_cast<float>(bits);
        if(!std::isfinite(v)) return false;
        if(addr==0x004c9cc4 && v<=-1 && v>=-40 && v==std::trunc(v) && !(result>>Gravity))
            result |= Word(-v)<<Gravity;
        else if(addr==0x0064e740 && v>=1 && v<=1800 && v==std::trunc(v) && !((result>>Seconds)&2047))
            result |= Word(v)<<Seconds;
        else return false;
    }
    if(!input.eof() || !result) return false;
    out=result;
    return true;
}
inline Word import_file() {
    std::ifstream file("WorldTour.pnach",std::ios::binary|std::ios::ate);
    Word w=0;
    if(file && file.tellg()<=16384 && file.seekg(0) && parse(file,w)) {
        std::puts("WorldTour.pnach applied to gameplay settings");
        return w;
    }
    std::puts("WorldTour.pnach missing or invalid - no edits applied");
    return 0;
}
inline Word resolve(Word w) {
    if(!(w&(Word(1)<<Import))) return w;
    static const Word data=import_file();
    w &= ~(Word(1)<<Import);
    if((data>>Seconds)&2047) w &= ~(Word(2047)<<Seconds);
    return w|data;
}
}
