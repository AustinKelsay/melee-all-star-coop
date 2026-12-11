#pragma once
#include "stream.hpp"

// Called only after the game's own UI has drawn into the window back buffer.
namespace coop_stream {
inline void picture(int w, int h) {
    auto p = page();
    if (!p || w < 2 || h < 2 || w > 3840 || h > 2160) return;
    static uint64_t last = 0;
    auto t = now();
    if (t - last < 14500000) return;
    last = t;
    GLint fbo, pack, row, skip_y, skip_x, align, buffer;
    glGetIntegerv(GL_READ_FRAMEBUFFER_BINDING, &fbo);
    glGetIntegerv(GL_PIXEL_PACK_BUFFER_BINDING, &pack);
    glGetIntegerv(GL_PACK_ROW_LENGTH, &row);
    glGetIntegerv(GL_PACK_SKIP_ROWS, &skip_y);
    glGetIntegerv(GL_PACK_SKIP_PIXELS, &skip_x);
    glGetIntegerv(GL_PACK_ALIGNMENT, &align);
    glBindFramebuffer(GL_READ_FRAMEBUFFER, 0);
    glGetIntegerv(GL_READ_BUFFER, &buffer);
    glReadBuffer(GL_BACK);
    glBindBuffer(GL_PIXEL_PACK_BUFFER, 0);
    glPixelStorei(GL_PACK_ROW_LENGTH, 0);
    glPixelStorei(GL_PACK_SKIP_ROWS, 0);
    glPixelStorei(GL_PACK_SKIP_PIXELS, 0);
    glPixelStorei(GL_PACK_ALIGNMENT, 4);
    // Odd means in flight. The reader drops torn frames instead of blocking play.
    __atomic_add_fetch(&p->frame, 1, __ATOMIC_SEQ_CST);
    p->width = w;
    p->height = h;
    glReadPixels(0, 0, w, h, GL_BGRA, GL_UNSIGNED_BYTE, p->pixels);
    __atomic_add_fetch(&p->frame, 1, __ATOMIC_RELEASE);
    glReadBuffer(buffer);
    glBindFramebuffer(GL_READ_FRAMEBUFFER, fbo);
    glBindBuffer(GL_PIXEL_PACK_BUFFER, pack);
    glPixelStorei(GL_PACK_ROW_LENGTH, row);
    glPixelStorei(GL_PACK_SKIP_ROWS, skip_y);
    glPixelStorei(GL_PACK_SKIP_PIXELS, skip_x);
    glPixelStorei(GL_PACK_ALIGNMENT, align);
}
}
