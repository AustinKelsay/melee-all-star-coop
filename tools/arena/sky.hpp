#pragma once
#include "awards.hpp"
#include <bitset>
#include <cstdio>

namespace local_play {
// Only the eligible host sees the preference file in its private mount.
// A fresh press inside the gallery changes the look. A held button that
// opened the page, or one released into the lobby, cannot toggle it.
struct Sky {
    // Values are the persistent preference. Starlight is always available.
    enum Look { starlight, aurora, sunrise, eclipse, golden_zenith, meteor, count };
    static constexpr const char* names[count]={"Starlight","Aurora","Sunrise","Eclipse","Golden Zenith","Meteor Shower"};
    static bool unlocked(Look sky,const campaign::Awards& record) {
        switch (sky) {
        case starlight: return true;
        case aurora: return record.earned() & 1;
        case sunrise: return record.earned() & 2;
        case eclipse: return record.cleared(campaign::Finale::boss);
        case meteor:
            return record.cleared(campaign::Finale::elite) && record.cleared(campaign::Finale::encore) &&
                   record.cleared(campaign::Finale::boss);
        case golden_zenith:
            return (record.earned() & 16) ||
                   std::bitset<campaign::Awards::fighter_count>(record.fighter_clears).count()>=5;
        default: return false;
        }
    }
    Look look=starlight;
    bool error=false;
    const char* name() const { return names[look]; }
    void update(const char* path, const campaign::Awards& record, bool open, bool pressed) {
        if (!path) {
            *this={};
            return;
        }
        if (!loaded) {
            if (auto* file=std::fopen(path,"rb")) {
                const int saved=std::fgetc(file);
                if (saved>='0' && saved<'0'+count) look=Look(saved-'0');
                std::fclose(file);
            }
            loaded=true;
        }
        if (!unlocked(look,record)) look=starlight;
        const bool cycle=open && inside && pressed && !held;
        inside=open;
        held=pressed;
        if (cycle) {
            auto next=look;
            do next=Look((next+1)%count); while (!unlocked(next,record));
            if (next==look) return;
            error=true;
            if (auto* file=std::fopen(path,"wb")) {
                const bool wrote=std::fputc('0'+next,file)!=EOF;
                error=std::fclose(file)!=0 || !wrote;
                if (!error) look=next;
            }
        }
    }
private:
    bool loaded=false, inside=false, held=false;
};
}
