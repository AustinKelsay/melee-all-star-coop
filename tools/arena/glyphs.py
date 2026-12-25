"""Rasterize the local bold sans face into a GX IA4 atlas at build time."""
from ctypes import CDLL, POINTER, c_char_p, c_double, c_int, c_void_p, c_ubyte


def atlas():
    lib = CDLL("libcairo.so.2")

    def call(name, result, *types):
        fn = getattr(lib, 'cairo_'+name)
        fn.argtypes = types
        fn.restype = result
        return fn

    create = call('image_surface_create', c_void_p, c_int, c_int, c_int)
    surface = create(2, 512, 256)  # CAIRO_FORMAT_A8
    ctx = call('create', c_void_p, c_void_p)(surface)
    call('select_font_face', None, c_void_p, c_char_p, c_int, c_int)(ctx, b'DejaVu Sans', 0, 1)
    call('set_font_size', None, c_void_p, c_double)(ctx, 26)
    call('set_source_rgba', None, c_void_p, *([c_double]*4))(ctx, 1, 1, 1, 1)
    move = call('move_to', None, c_void_p, c_double, c_double)
    show = call('show_text', None, c_void_p, c_char_p)
    measure = call('text_extents', None, c_void_p, c_char_p, POINTER(c_double))
    widths = []
    for i in range(95):
        move(ctx, i % 16 * 32 + 2, i // 16 * 40 + 29)
        char = bytes([32+i])
        show(ctx, char)
        box = (c_double*6)()
        measure(ctx, char, box)
        widths.append(round(box[4]))
    call('surface_flush', None, c_void_p)(surface)
    data = call('image_surface_get_data', POINTER(c_ubyte), c_void_p)(surface)
    pixels = []
    for y in range(0, 256, 4):
        for x in range(0, 512, 8):
            for row in range(y,y+4):
                for col in range(x,x+8):
                    pixels.append(255 if row>=240 else (data[512*row+col] & 240) | 15)
    call('destroy', None, c_void_p)(ctx)
    call('surface_destroy', None, c_void_p)(surface)
    return ('static const u8 advances[] = {' + ','.join(map(str,widths)) + '};\n'
            'static u8 letters[] __attribute__((aligned(32))) = {\n' +
            ''.join(','.join(map(str,pixels[i:i+32]))+',\n' for i in range(0,len(pixels),32)) + '};\n')
