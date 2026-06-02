import struct, zlib, random, math

size = 512
random.seed(42)

def smoothstep(t):
    return t * t * (3 - 2 * t)

def lerp(a, b, t):
    return a + t * (b - a)

def grad(h, x, y):
    vectors = [(1,1),(-1,1),(1,-1),(-1,-1),(1,0),(-1,0),(0,1),(0,-1)]
    g = vectors[h % 8]
    return g[0]*x + g[1]*y

perm = list(range(256))
random.shuffle(perm)
perm *= 2

def perlin(x, y):
    xi, yi = int(x) & 255, int(y) & 255
    xf, yf = x - int(x), y - int(y)
    u, v = smoothstep(xf), smoothstep(yf)
    aa = perm[perm[xi]   + yi]
    ab = perm[perm[xi]   + yi+1]
    ba = perm[perm[xi+1] + yi]
    bb = perm[perm[xi+1] + yi+1]
    return lerp(lerp(grad(aa,xf,yf), grad(ba,xf-1,yf),u),
                lerp(grad(ab,xf,yf-1), grad(bb,xf-1,yf-1),u), v)

def octave_noise(x, y):
    v  = perlin(x * 1,   y * 1)   * 0.5
    v += perlin(x * 2,   y * 2)   * 0.25
    v += perlin(x * 4,   y * 4)   * 0.125
    v += perlin(x * 8,   y * 8)   * 0.0625
    v += perlin(x * 16,  y * 16)  * 0.03125
    return v

pixels = []
for y in range(size):
    for x in range(size):
        v = octave_noise(x / size * 4, y / size * 4)
        v = int((v + 1) * 127.5)
        v = max(0, min(255, v))
        pixels.append(v)

def png(pixels, size):
    def chunk(name, data):
        c = zlib.crc32(name + data) & 0xffffffff
        return struct.pack('>I', len(data)) + name + data + struct.pack('>I', c)
    raw = b''
    for y in range(size):
        raw += b'\x00' + bytes(pixels[y*size:(y+1)*size])
    compressed = zlib.compress(raw)
    ihdr = struct.pack('>IIBBBBB', size, size, 8, 0, 0, 0, 0)
    return b'\x89PNG\r\n\x1a\n' + chunk(b'IHDR', ihdr) + chunk(b'IDAT', compressed) + chunk(b'IEND', b'')

open('resources/heightmap.png', 'wb').write(png(pixels, size))
print('Done — heightmap.png created')
