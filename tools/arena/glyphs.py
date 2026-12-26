"""Rasterize the local bold sans face into a GX IA4 atlas at build time."""
from ctypes import CDLL, POINTER, c_char_p, c_double, c_int, c_void_p, c_ubyte


# The 95 printable ASCII characters fit in a 10 by 10 grid. All cells
# stay aligned on the three mip levels. Reserve the last five for solids.
SIDE, CELL, COLUMNS, EM, ORIGIN, BASELINE = 1024, 100, 10, 78, 9, 75


def rasterize():
    lib = CDLL("libcairo.so.2")

    def call(name, result, *types):
        fn = getattr(lib, 'cairo_'+name)
        fn.argtypes = types
        fn.restype = result
        return fn

    create = call('image_surface_create', c_void_p, c_int, c_int, c_int)
    surface = create(2, SIDE, SIDE)  # CAIRO_FORMAT_A8
    ctx = call('create', c_void_p, c_void_p)(surface)
    call('select_font_face', None, c_void_p, c_char_p, c_int, c_int)(ctx, b'DejaVu Sans', 0, 1)
    call('set_font_size', None, c_void_p, c_double)(ctx, EM)
    call('set_source_rgba', None, c_void_p, *([c_double]*4))(ctx, 1, 1, 1, 1)
    move = call('move_to', None, c_void_p, c_double, c_double)
    show = call('show_text', None, c_void_p, c_char_p)
    measure = call('text_extents', None, c_void_p, c_char_p, POINTER(c_double))
    widths = []
    for i in range(95):
        move(ctx, i % COLUMNS * CELL + ORIGIN, i // COLUMNS * CELL + BASELINE)
        char = bytes([32+i])
        show(ctx, char)
        box = (c_double*6)()
        measure(ctx, char, box)
        widths.append(round(box[4]))
    call('surface_flush', None, c_void_p)(surface)
    data = call('image_surface_get_data', POINTER(c_ubyte), c_void_p)(surface)
    alpha = bytearray(data[:SIDE*SIDE])
    call('destroy', None, c_void_p)(ctx)
    call('surface_destroy', None, c_void_p)(surface)
    for row in range(960, SIDE):
        alpha[row*SIDE+504:row*SIDE+536] = bytes([255])*32

    # Box-filter coverage before reducing to four-bit alpha. Small HUD text
    # and the 1x software renderer then sample the same shapes as HD menus.
    levels = [alpha]
    for side in (SIDE, SIDE//2):
        src = levels[-1]
        levels.append(bytes((src[i]+src[i+1]+src[i+side]+src[i+side+1]+2)//4
                            for y in range(0, side, 2)
                            for i in range(y*side, (y+1)*side, 2)))
    return widths, levels


def atlas():
    widths, levels = rasterize()
    pixels = bytearray()
    for level, alpha in enumerate(levels):
        side = SIDE >> level
        ia4 = alpha.translate(bytes((i & 240) | 15 for i in range(256)))
        for y in range(0, side, 4):
            for x in range(0, side, 8):
                for row in range(y,y+4):
                    start = row*side+x
                    pixels.extend(ia4[start:start+8])
    return (f'enum {{ LH_SIDE={SIDE}, LH_CELL={CELL}, LH_COLS={COLUMNS}, LH_EM={EM}, '
            f'LH_ORIGIN={ORIGIN}, LH_BASELINE={BASELINE} }};\n'
            'static const u8 advances[] = {' + ','.join(map(str,widths)) + '};\n'
            'static const u8 letters[] __attribute__((aligned(32))) = {\n' +
            ''.join(','.join(map(str,pixels[i:i+32]))+',\n' for i in range(0,len(pixels),32)) + '};\n')
