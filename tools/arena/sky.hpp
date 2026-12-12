#pragma once
#include <cstdio>

namespace local_play {
// Only the eligible host sees the preference file in its private mount.
// A fresh press inside the gallery changes the look. A held button that
// opened the page, or one released into the lobby, cannot toggle it.
struct Sky {
    bool aurora=false, error=false;
    void update(const char* path, unsigned medals, bool open, bool pressed) {
        if (!path || !(medals&1)) {
            *this={};
            return;
        }
        if (!loaded) {
            if (auto* file=std::fopen(path,"rb")) {
                aurora=std::fgetc(file)=='1';
                std::fclose(file);
            }
            loaded=true;
        }
        if (open && inside && pressed && !held) {
            error=true;
            if (auto* file=std::fopen(path,"wb")) {
                const bool wrote=std::fputc(aurora?'0':'1',file)!=EOF;
                error=std::fclose(file)!=0 || !wrote;
                if (!error) aurora=!aurora;
            }
        }
        inside=open;
        held=pressed;
    }
private:
    bool loaded=false, inside=false, held=false;
};
}
