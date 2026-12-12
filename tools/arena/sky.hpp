#pragma once
#include <cstdio>

namespace local_play {
// Only the eligible host sees the preference file in its private mount.
// A fresh press inside the gallery changes the look. A held button that
// opened the page, or one released into the lobby, cannot toggle it.
struct Sky {
    // Values are the persistent preference. Starlight is always available.
    enum Look { starlight, aurora, sunrise };
    Look look=starlight;
    bool error=false;
    const char* name() const {
        return look==sunrise ? "Sunrise" : look==aurora ? "Aurora" : "Starlight";
    }
    void update(const char* path, unsigned medals, bool open, bool pressed) {
        if (!path || !(medals&3)) {
            *this={};
            return;
        }
        if (!loaded) {
            if (auto* file=std::fopen(path,"rb")) {
                const int saved=std::fgetc(file);
                if (saved=='1' && (medals&1)) look=aurora;
                if (saved=='2' && (medals&2)) look=sunrise;
                std::fclose(file);
            }
            loaded=true;
        }
        if (open && inside && pressed && !held) {
            const auto next=look==starlight && (medals&1) ? aurora :
                            look!=sunrise && (medals&2) ? sunrise : starlight;
            error=true;
            if (auto* file=std::fopen(path,"wb")) {
                const bool wrote=std::fputc('0'+next,file)!=EOF;
                error=std::fclose(file)!=0 || !wrote;
                if (!error) look=next;
            }
        }
        inside=open;
        held=pressed;
    }
private:
    bool loaded=false, inside=false, held=false;
};
}
