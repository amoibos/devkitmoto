/*-------------------------------------------------------------------------
   motopic.c - convert PNG pictures for Thomson MO and TO computers

   Copyright (C) 2026, devkitMOTO contributors

   This library is free software; you can redistribute it and/or modify it
   under the terms of the GNU General Public License as published by the
   Free Software Foundation; either version 2, or (at your option) any
   later version.

   This library is distributed in the hope that it will be useful,
   but WITHOUT ANY WARRANTY; without even the implied warranty of
   MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
   GNU General Public License for more details.

   You should have received a copy of the GNU General Public License
   along with this library; see the file COPYING. If not, write to the
   Free Software Foundation, 51 Franklin Street, Fifth Floor, Boston,
   MA 02110-1301, USA.
-------------------------------------------------------------------------*/

/* Output, unpacked by moto_unpack ():
 *   width in columns of 8 pixels, height, type (bit 0: TO, bit 7: with palette)
 *   if there is a palette: 16 * 2 bytes as for moto_palette_load ()
 *   packed pixels, packed attributes
 *
 * Both are packed column by column, from top to bottom. No code crosses the
 * end of a column.
 *   0 n6..n0             n + 1 bytes follow
 *   1 0 n5..n0, rows << 4 | columns
 *                        copy n + 2 bytes that are rows above and columns to the left
 *   1 1 n5..n0, 2 bytes  copy n + 3 bytes, the distance is added to the screen address
 */

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef unsigned char BYTE;
typedef struct { double r, g, b; } RGB;        /* 0 to 1, as in the PNG file */

#define LINE 40                 /* bytes per line of the screen */
#define CONTRAST 0.12           /* how much to avoid mixing very different colors */

enum { MO5, TO770, TO8 };

/* Brightness of the 16 levels of the TO8 */
static const BYTE level[16] = { 0, 100, 127, 147, 163, 179, 191, 203, 215, 223, 231, 239, 243, 247, 251, 255 };
/* The fixed colors as levels: red, green, blue */
static BYTE palette[16][3] = {
  { 0, 0, 0 }, { 15, 0, 0 }, { 0, 15, 0 }, { 15, 15, 0 }, { 0, 0, 15 }, { 15, 0, 15 }, { 0, 15, 15 }, { 15, 15, 15 },
  { 7, 7, 7 }, { 10, 3, 3 }, { 3, 10, 3 }, { 10, 10, 3 }, { 3, 3, 10 }, { 10, 3, 10 }, { 7, 14, 14 }, { 11, 3, 0 }
};

static void
die (const char *msg, const char *arg)
{
  fprintf (stderr, "motopic: %s%s%s\n", msg, arg ? ": " : "", arg ? arg : "");
  exit (1);
}

static void *
alloc (size_t n)
{
  void *p = calloc (n ? n : 1, 1);
  if (!p)
    die ("out of memory", NULL);
  return p;
}

static void
usage (void)
{
  fprintf (stderr,
           "Usage: motopic [options] input.png output.pic\n"
           "Converts a picture to 320 x 200 pixels with two colors for each group of 8 pixels.\n"
           "  -m model    mo5 (default), to770 or to8; to8 chooses the best 16 of 4096 colors\n"
           "  -s WxH      size, e.g. 256x160. Scales the picture and cuts off what is too much\n"
           "  -r X,Y,W,H  only convert this part of the scaled picture, e.g. an open door\n"
           "  -p file     to8: use the colors of this converted picture, needed for parts\n"
           "  -d percent  dithering, 0 to 100 (default)\n"
           "  -o file     write a preview (PNG)\n"
           "X and W have to be multiples of 8.\n");
  exit (1);
}

static BYTE *
load (const char *name, size_t *size)
{
  FILE *f = fopen (name, "rb");
  BYTE *data = NULL;
  size_t n = 0, room = 0, got;

  if (!f)
    die ("can't open input file", name);
  do
    {
      if (n == room && !(data = realloc (data, room = 2 * room + 65536)))
        die ("out of memory", NULL);
      n += got = fread (data + n, 1, room - n, f);
    }
  while (got);
  if (ferror (f))
    die ("can't read input file", name);
  fclose (f);
  *size = n;
  return data;
}

static void
save (const char *name, const BYTE *data, size_t size)
{
  FILE *f = fopen (name, "wb");

  if (!f)
    die ("can't create output file", name);
  fwrite (data, 1, size, f);
  if (ferror (f) | fclose (f))
    die ("can't write output file", name);
}

/* --- PNG ----------------------------------------------------------------- */

static struct { const BYTE *data; size_t size, pos; unsigned bits; int count; } in;

static unsigned
bits (int n)
{
  unsigned v;

  while (in.count < n)
    {
      if (in.pos >= in.size)
        die ("the PNG file is damaged", NULL);
      in.bits |= (unsigned) in.data[in.pos++] << in.count;
      in.count += 8;
    }
  v = in.bits & ((1u << n) - 1);
  in.bits >>= n;
  in.count -= n;
  return v;
}

typedef struct { short count[16], symbol[288]; } HUFFMAN;

static void
huffman (HUFFMAN *h, const BYTE *length, int n)
{
  int first[16], i;

  memset (h, 0, sizeof *h);
  for (i = 0; i < n; i++)
    h->count[length[i]]++;
  h->count[0] = 0;
  for (first[1] = 0, i = 1; i < 15; i++)
    first[i + 1] = first[i] + h->count[i];
  for (i = 0; i < n; i++)
    if (length[i])
      h->symbol[first[length[i]]++] = i;
}

static int
decode (const HUFFMAN *h)
{
  int code = 0, first = 0, index = 0;

  for (int n = 1; n < 16; n++)
    {
      code |= bits (1);
      if (code - first < h->count[n])
        return h->symbol[index + code - first];
      index += h->count[n];
      first = (first + h->count[n]) << 1;
      code <<= 1;
    }
  die ("the PNG file is damaged", NULL);
  return 0;
}

static void
inflate (const BYTE *data, size_t size, BYTE *out, size_t room)
{
  static const BYTE order[19] = { 16, 17, 18, 0, 8, 7, 9, 6, 10, 5, 11, 4, 12, 3, 13, 2, 14, 1, 15 };
  static const short base[29] = { 3, 4, 5, 6, 7, 8, 9, 10, 11, 13, 15, 17, 19, 23, 27, 31, 35, 43, 51, 59,
                                  67, 83, 99, 115, 131, 163, 195, 227, 258 };
  size_t n = 0;
  int last;

  memset (&in, 0, sizeof in);
  in.data = data;
  in.size = size;
  bits (16);                    /* zlib header */
  do
    {
      BYTE length[320] = { 0 };
      HUFFMAN codes, distances;
      int type, i;

      last = bits (1);
      type = bits (2);
      if (type == 0)
        {
          size_t count;
          bits (in.count & 7);
          count = bits (16);
          bits (16);
          if (count > room - n)
            die ("the PNG file is damaged", NULL);
          while (count--)
            out[n++] = bits (8);
          continue;
        }
      if (type == 1)
        {
          memset (length, 8, 288);
          memset (length + 144, 9, 112);
          memset (length + 256, 7, 24);
          huffman (&codes, length, 288);
          memset (length, 5, 30);
          huffman (&distances, length, 30);
        }
      else if (type == 2)
        {
          int literals = bits (5) + 257, dists = bits (5) + 1, lengths = bits (4) + 4;
          for (i = 0; i < lengths; i++)
            length[order[i]] = bits (3);
          huffman (&codes, length, 19);
          memset (length, 0, sizeof length);
          for (i = 0; i < literals + dists;)
            {
              int c = decode (&codes), repeat = 1, value = c;
              if (c >= 16)
                {
                  value = c == 16 && i ? length[i - 1] : 0;
                  repeat = c == 16 ? 3 + bits (2) : c == 17 ? 3 + bits (3) : 11 + bits (7);
                }
              if (i + repeat > literals + dists || literals > 286)
                die ("the PNG file is damaged", NULL);
              while (repeat--)
                length[i++] = value;
            }
          huffman (&codes, length, literals);
          huffman (&distances, length + literals, dists);
        }
      else
        die ("the PNG file is damaged", NULL);

      for (int c; (c = decode (&codes)) != 256;)
        {
          size_t count, distance;
          if (c < 256)
            {
              if (n == room)
                die ("the PNG file is damaged", NULL);
              out[n++] = c;
              continue;
            }
          if ((c -= 257) > 28)
            die ("the PNG file is damaged", NULL);
          count = base[c] + bits (c < 8 || c == 28 ? 0 : (c - 4) / 4);
          if ((c = decode (&distances)) > 29)
            die ("the PNG file is damaged", NULL);
          distance = c < 4 ? c + 1 : ((2 + (c & 1)) << (c / 2 - 1)) + 1;
          if (c >= 4)
            distance += bits (c / 2 - 1);
          if (distance > n || count > room - n)
            die ("the PNG file is damaged", NULL);
          for (; count--; n++)
            out[n] = out[n - distance];
        }
    }
  while (!last);
  if (n != room)
    die ("the PNG file is damaged", NULL);
}

static unsigned
get32 (const BYTE *p)
{
  return (unsigned) p[0] << 24 | p[1] << 16 | p[2] << 8 | p[3];
}

static RGB *
read_png (const char *name, int *width, int *height)
{
  size_t size, pos = 8, packed = 0, stride;
  BYTE *file = load (name, &size), *z = alloc (size), *raw, *row, *above;
  const BYTE *colors = NULL, *alpha = NULL;
  unsigned w = 0, h = 0, ncolors = 0, nalpha = 0;
  int depth = 0, type = 0, channels, bpp;
  RGB *out;

  if (size < 8 || memcmp (file, "\x89PNG\r\n\x1a\n", 8))
    die ("this is not a PNG file", name);
  while (pos + 12 <= size)
    {
      unsigned n = get32 (file + pos);
      const BYTE *p = file + pos + 8, *id = p - 4;
      if (n > size - pos - 12)
        die ("the PNG file is damaged", name);
      if (!memcmp (id, "IHDR", 4) && n == 13)
        {
          w = get32 (p);
          h = get32 (p + 4);
          depth = p[8];
          type = p[9];
          if (p[12])
            die ("interlaced PNG files are not supported", name);
        }
      else if (!memcmp (id, "PLTE", 4))
        colors = p, ncolors = n / 3;
      else if (!memcmp (id, "tRNS", 4))
        alpha = p, nalpha = n;
      else if (!memcmp (id, "IDAT", 4))
        {
          memcpy (z + packed, p, n);
          packed += n;
        }
      pos += n + 12;
    }
  channels = type == 0 || type == 3 ? 1 : type == 2 ? 3 : type == 4 ? 2 : type == 6 ? 4 : 0;
  if (!w || !h || w > 16384 || h > 16384 || !channels || (type == 3 && !colors)
      || (depth != 8 && depth != 16 && !(channels == 1 && (depth == 1 || depth == 2 || depth == 4)))
      || (type == 3 && depth == 16))
    die ("the PNG file is damaged", name);

  stride = ((size_t) w * channels * depth + 7) / 8;
  bpp = channels * depth < 8 ? 1 : channels * depth / 8;
  raw = alloc ((stride + 1) * h);
  inflate (z, packed, raw, (stride + 1) * h);
  out = alloc ((size_t) w * h * sizeof *out);
  above = alloc (stride);
  for (unsigned y = 0; y < h; y++, above = row)
    {
      int filter = raw[y * (stride + 1)];
      row = raw + y * (stride + 1) + 1;
      for (size_t i = 0; i < stride; i++)
        {
          int a = i >= (size_t) bpp ? row[i - bpp] : 0, b = above[i], c = i >= (size_t) bpp ? above[i - bpp] : 0;
          int pa = abs (b - c), pb = abs (a - c), pc = abs (a + b - 2 * c);
          row[i] += filter == 1 ? a : filter == 2 ? b : filter == 3 ? (a + b) / 2
            : filter == 4 ? (pa <= pb && pa <= pc ? a : pb <= pc ? b : c) : 0;
        }
      for (unsigned x = 0; x < w; x++)
        {
          double v[4], opaque = 1;
          for (int i = 0; i < channels; i++)
            if (depth >= 8)
              v[i] = row[(x * channels + i) * depth / 8];
            else
              v[i] = row[x * depth / 8] >> (8 - depth - x * depth % 8) & ((1 << depth) - 1);
          if (type == 3)
            {
              unsigned c = v[0];
              if (c >= ncolors)
                die ("the PNG file is damaged", name);
              opaque = c < nalpha ? alpha[c] / 255.0 : 1;
              for (int i = 0; i < 3; i++)
                v[i] = colors[3 * c + i];
            }
          else
            {
              if (depth < 8)
                v[0] = v[0] * 255 / ((1 << depth) - 1);
              if (channels == 2 || channels == 4)
                opaque = v[channels - 1] / 255;
              if (channels < 3)
                v[1] = v[2] = v[0];
            }
          /* Transparent parts become black. */
          out[(size_t) y * w + x] = (RGB) { v[0] / 255 * opaque, v[1] / 255 * opaque, v[2] / 255 * opaque };
        }
    }
  free (file);
  free (z);
  free (raw);
  *width = w;
  *height = h;
  return out;
}

static size_t
chunk (BYTE *out, const char *id, const BYTE *data, unsigned n)
{
  unsigned crc = ~0u;

  for (int i = 0; i < 4; i++)
    {
      out[i] = n >> (24 - 8 * i);
      out[4 + i] = id[i];
    }
  if (n)
    memcpy (out + 8, data, n);
  for (unsigned i = 0; i < n + 4; i++)
    {
      crc ^= out[4 + i];
      for (int k = 0; k < 8; k++)
        crc = crc >> 1 ^ (crc & 1 ? 0xedb88320u : 0);
    }
  for (int i = 0; i < 4; i++)
    out[8 + n + i] = ~crc >> (24 - 8 * i);
  return n + 12;
}

/* 8 bit colors, not compressed */
static void
write_png (const char *name, const BYTE *rgb, int w, int h)
{
  size_t line = 3 * w + 1, n = 2, size;
  BYTE *z = alloc (h * (line + 5) + 6), *file = alloc (h * (line + 5) + 100);
  BYTE header[13] = { 0, 0, w >> 8, w, 0, 0, h >> 8, h, 8, 2 };
  unsigned a = 1, b = 0;

  z[0] = 0x78;
  z[1] = 0x01;
  for (int y = 0; y < h; y++)
    {
      BYTE *p = z + n;
      p[0] = y == h - 1;
      p[1] = line;
      p[2] = line >> 8;
      p[3] = ~line;
      p[4] = ~line >> 8;
      memcpy (p + 6, rgb + 3 * w * y, 3 * w);
      for (size_t i = 0; i < line; i++)
        {
          a = (a + p[5 + i]) % 65521;
          b = (b + a) % 65521;
        }
      n += line + 5;
    }
  z[n++] = b >> 8;
  z[n++] = b;
  z[n++] = a >> 8;
  z[n++] = a;
  memcpy (file, "\x89PNG\r\n\x1a\n", 8);
  size = 8;
  size += chunk (file + size, "IHDR", header, 13);
  size += chunk (file + size, "IDAT", z, n);
  size += chunk (file + size, "IEND", NULL, 0);
  save (name, file, size);
  free (z);
  free (file);
}

/* --- size ---------------------------------------------------------------- */

static double linear (double v) { return pow (v, 2.2); }
static double gamma22 (double v) { return pow (v, 1 / 2.2); }

/* Each new pixel is the average of the area that it covers. */
static RGB *
scale (const RGB *from, int w, int h, int nw, int nh)
{
  double f = (double) w / nw < (double) h / nh ? (double) w / nw : (double) h / nh;
  double left = (w - f * nw) / 2, top = (h - f * nh) / 2;
  RGB *out = alloc ((size_t) nw * nh * sizeof *out);

  for (int y = 0; y < nh; y++)
    for (int x = 0; x < nw; x++)
      {
        double x0 = left + x * f, x1 = x0 + f, y0 = top + y * f, y1 = y0 + f, sum = 0, r = 0, g = 0, b = 0;
        for (int v = (int) y0; v < h && v < y1; v++)
          for (int u = (int) x0; u < w && u < x1; u++)
            {
              double a = (fmin (u + 1, x1) - fmax (u, x0)) * (fmin (v + 1, y1) - fmax (v, y0));
              const RGB *p = from + (size_t) v * w + u;
              if (a <= 0)
                continue;
              sum += a;
              r += a * linear (p->r);
              g += a * linear (p->g);
              b += a * linear (p->b);
            }
        if (sum <= 0)
          sum = 1;
        out[y * nw + x] = (RGB) { gamma22 (r / sum), gamma22 (g / sum), gamma22 (b / sum) };
      }
  return out;
}

/* --- colors -------------------------------------------------------------- */

static double luma (RGB c) { return 0.299 * c.r + 0.587 * c.g + 0.114 * c.b; }

static double
difference (RGB a, RGB b)
{
  RGB d = { a.r - b.r, a.g - b.g, a.b - b.b };
  double y = luma (d);
  return (d.r * d.r + d.g * d.g + d.b * d.b) / 3 + 2 * y * y;
}

static RGB
color (const BYTE *c)
{
  return (RGB) { level[c[0]] / 255.0, level[c[1]] / 255.0, level[c[2]] / 255.0 };
}

static int
darker (const void *a, const void *b)
{
  double x = luma (color (a)), y = luma (color (b));
  return x < y ? -1 : x > y ? 1 : memcmp (a, b, 3);
}

/* k-means, starting with colors that are far from each other. The result is
   sorted: color 0 is black, 15 the brightest one. */
static void
choose_palette (const RGB *p, int n)
{
  RGB center[16];
  double *distance = alloc (n * sizeof *distance);
  int next = 0;

  for (int i = 1; i < n; i++)
    if (luma (p[i]) < luma (p[next]))
      next = i;
  for (int c = 0; c < 16; c++)
    {
      center[c] = p[next];
      next = 0;
      for (int i = 0; i < n; i++)
        {
          double d = difference (p[i], center[c]);
          if (!c || d < distance[i])
            distance[i] = d;
          if (distance[i] > distance[next])
            next = i;
        }
    }
  for (int round = 0; round < 30; round++)
    {
      RGB sum[16] = { { 0 } };
      int count[16] = { 0 };
      for (int i = 0; i < n; i++)
        {
          int best = 0;
          double d = 1e9, e;
          for (int c = 0; c < 16; c++)
            if ((e = difference (p[i], center[c])) < d)
              d = e, best = c;
          sum[best].r += p[i].r;
          sum[best].g += p[i].g;
          sum[best].b += p[i].b;
          count[best]++;
        }
      for (int c = 0; c < 16; c++)
        if (count[c])
          center[c] = (RGB) { sum[c].r / count[c], sum[c].g / count[c], sum[c].b / count[c] };
    }
  /* There are no levels between 0 and 100 of 255, so dark colors do not exist.
     Black is always available: choose colors that are right if mixed with it. */
  memset (palette, 0, sizeof palette);
  for (int c = 1; c < 16; c++)
    {
      RGB want = { linear (center[c].r), linear (center[c].g), linear (center[c].b) };
      double best = 1e9;
      for (int i = 1; i < 4096; i++)
        {
          BYTE v[3] = { i & 15, i >> 4 & 15, i >> 8 };
          RGB full = color (v), l = { linear (full.r), linear (full.g), linear (full.b) }, mix;
          double t = (want.r * l.r + want.g * l.g + want.b * l.b) / (l.r * l.r + l.g * l.g + l.b * l.b), error;
          int used = 0;
          t = t > 1 ? 1 : t;
          mix = (RGB) { gamma22 (t * l.r), gamma22 (t * l.g), gamma22 (t * l.b) };
          error = difference (mix, center[c]) + CONTRAST * difference (full, (RGB) { 0, 0, 0 }) * t * (1 - t);
          for (int k = 1; k < c; k++)
            used |= !memcmp (palette[k], v, 3);
          if (error < best && !used)
            {
              best = error;
              memcpy (palette[c], v, 3);
            }
        }
    }
  qsort (palette, 16, 3, darker);
  free (distance);
}

/* Choose two colors for each group of 8 pixels. A pixel is a mixture of both,
   made by ordered dithering: neighboring groups and changed parts of a picture
   fit together, and the result can be packed well. */
static void
convert (const RGB *p, int stride, int x0, int y0, int columns, int height, double dither,
         BYTE *pixels, BYTE *fg, BYTE *bg)
{
  static const BYTE bayer[4][4] = { { 0, 8, 2, 10 }, { 12, 4, 14, 6 }, { 3, 11, 1, 9 }, { 15, 7, 13, 5 } };
  RGB c[16], l[16];

  for (int i = 0; i < 16; i++)
    {
      c[i] = color (palette[i]);
      l[i] = (RGB) { linear (c[i].r), linear (c[i].g), linear (c[i].b) };
    }
  for (int column = 0; column < columns; column++)
    for (int y = 0; y < height; y++)
      {
        const RGB *q = p + (size_t) (y0 + y) * stride + x0 + 8 * column;
        int at = y * columns + column, above = y ? at - columns : -1;
        double best = 1e9;
        RGB want[8];

        for (int i = 0; i < 8; i++)
          want[i] = (RGB) { linear (q[i].r), linear (q[i].g), linear (q[i].b) };
        for (int a = 0; a < 16; a++)
          for (int b = a; b < 16; b++)
            {
              RGB d = { l[b].r - l[a].r, l[b].g - l[a].g, l[b].b - l[a].b };
              double size = d.r * d.r + d.g * d.g + d.b * d.b, contrast = difference (c[a], c[b]);
              /* Keep the colors of the line above if this is nearly as good. */
              double error = above >= 0 && bg[above] == a && fg[above] == b ? 0 : 0.002;
              int set = 0;

              for (int i = 0; i < 8 && error < best; i++)
                {
                  double limit = 0.5 + ((bayer[(y0 + y) & 3][i & 3] + 0.5) / 16 - 0.5) * dither, t = 0;
                  RGB mix;
                  if (size > 0)
                    t = ((want[i].r - l[a].r) * d.r + (want[i].g - l[a].g) * d.g + (want[i].b - l[a].b) * d.b) / size;
                  t = t < 0 ? 0 : t > 1 ? 1 : t;
                  if (t > limit)
                    set |= 0x80 >> i;
                  mix = (RGB) { gamma22 (l[a].r + t * d.r), gamma22 (l[a].g + t * d.g), gamma22 (l[a].b + t * d.b) };
                  error += dither * (difference (mix, q[i]) + CONTRAST * contrast * t * (1 - t))
                    + (1 - dither) * difference (t > limit ? c[b] : c[a], q[i]);
                }
              if (error < best)
                {
                  best = error;
                  pixels[at] = set;
                  bg[at] = a;
                  fg[at] = b;
                }
            }
        /* Only one color: use the attribute of the line above if it contains that color. */
        if (pixels[at] == 0 || pixels[at] == 0xff)
          {
            int one = pixels[at] ? fg[at] : bg[at];
            if (above >= 0 && (bg[above] == one || fg[above] == one))
              {
                bg[at] = bg[above];
                fg[at] = fg[above];
              }
            else
              bg[at] = fg[at] = one;
            pixels[at] = bg[at] == one ? 0 : 0xff;
          }
      }
}

/* --- packing ------------------------------------------------------------- */

/* The shortest way to write each column, using everything to the left of it.
   data is ordered by columns. Returns the end of the output. */
static BYTE *
pack (const BYTE *data, int columns, int height, BYTE *out)
{
  for (int column = 0; column < columns; column++)
    {
      const BYTE *d = data + column * height;
      int cost[201], length[200], from[200];    /* from: -1 for bytes, else position in data */
      int near[200];

      cost[height] = 0;
      for (int y = height - 1; y >= 0; y--)
        {
          cost[y] = 1 << 30;
          for (int n = 1; n <= height - y && n <= 128; n++)
            if (1 + n + cost[y + n] < cost[y])
              {
                cost[y] = 1 + n + cost[y + n];
                length[y] = n;
                from[y] = -1;
              }
          for (int s = column * height + y - 1; s >= 0; s--)
            {
              int sc = s / height, sy = s % height, max = height - (sc == column ? y : sy > y ? sy : y), n = 0;
              int close = column - sc < 16 && y >= sy && y - sy < 16;
              while (n < max && n < 66 && data[s + n] == d[y + n])
                n++;
              for (; n >= 2; n--)
                {
                  if (close && n <= 65 && 2 + cost[y + n] < cost[y])
                    {
                      cost[y] = 2 + cost[y + n];
                      length[y] = n;
                      from[y] = s;
                      near[y] = 1;
                    }
                  if (n >= 3 && 3 + cost[y + n] < cost[y])
                    {
                      cost[y] = 3 + cost[y + n];
                      length[y] = n;
                      from[y] = s;
                      near[y] = 0;
                    }
                }
            }
        }
      for (int y = 0; y < height; y += length[y])
        {
          int n = length[y], rows, cols, distance;
          if (from[y] < 0)
            {
              *out++ = n - 1;
              memcpy (out, d + y, n);
              out += n;
              continue;
            }
          rows = y - from[y] % height;
          cols = column - from[y] / height;
          if (near[y])
            {
              *out++ = 0x80 | (n - 2);
              *out++ = rows << 4 | cols;
              continue;
            }
          distance = -(rows * LINE + cols);
          *out++ = 0xc0 | (n - 3);
          *out++ = distance >> 8;
          *out++ = distance;
        }
    }
  return out;
}

static BYTE
attribute (int model, int fg, int bg)
{
  if (model == MO5)
    return fg << 4 | bg;
  return (fg & 7) << 3 | (bg & 7) | (fg & 8 ? 0 : 0x40) | (bg & 8 ? 0 : 0x80);
}

int
main (int argc, char **argv)
{
  const char *input = NULL, *output = NULL, *preview = NULL, *colors = NULL;
  int model = MO5, w = 0, h = 0, sw = 0, sh = 0, rx = 0, ry = 0, rw = 0, rh = 0, dither = 100, columns;
  BYTE *pixels, *fg, *bg, *planes, *file, *p;
  char rest;
  RGB *picture;

  for (int i = 1; i < argc; i++)
    {
      const char *v = i + 1 < argc ? argv[i + 1] : NULL;
      if (argv[i][0] != '-')
        {
          if (output)
            usage ();
          *(input ? &output : &input) = argv[i];
          continue;
        }
      if (!v || strlen (argv[i]) != 2)
        usage ();
      i++;
      switch (argv[i - 1][1])
        {
        case 'm':
          model = !strcmp (v, "mo5") ? MO5 : !strcmp (v, "to770") ? TO770 : !strcmp (v, "to8") ? TO8 : -1;
          if (model < 0)
            die ("unknown model", v);
          break;
        case 's':
          if (sscanf (v, "%dx%d%c", &sw, &sh, &rest) != 2 || sw < 1 || sh < 1)
            usage ();
          break;
        case 'r':
          if (sscanf (v, "%d,%d,%d,%d%c", &rx, &ry, &rw, &rh, &rest) != 4 || rx < 0 || ry < 0 || rw < 1 || rh < 1)
            usage ();
          break;
        case 'd':
          if (sscanf (v, "%d%c", &dither, &rest) != 1 || dither < 0 || dither > 100)
            usage ();
          break;
        case 'p':
          colors = v;
          break;
        case 'o':
          preview = v;
          break;
        default:
          usage ();
        }
    }
  if (!output)
    usage ();
  if (colors && model != TO8)
    die ("-p needs -m to8", NULL);

  picture = read_png (input, &w, &h);
  if (sw)
    {
      if (sw > 320 || sh > 200)
        die ("the size is limited to 320x200", NULL);
      picture = scale (picture, w, h, sw, sh);
      w = sw;
      h = sh;
    }
  if (!rw)
    {
      rw = w;
      rh = h;
    }
  if (rw > 320 || rh > 200)
    die ("the picture is larger than 320x200, use -s", input);
  if (rw % 8 || rx % 8)
    die ("the width and position have to be multiples of 8, use -s", input);
  if (rx > w - rw || ry > h - rh)
    die ("the part is outside of the picture", input);

  if (colors)
    {
      size_t size;
      BYTE *other = load (colors, &size);
      if (size < 35 || !(other[2] & 0x80))
        die ("this picture has no colors", colors);
      for (int i = 0; i < 16; i++)
        {
          palette[i][0] = other[4 + 2 * i] & 15;
          palette[i][1] = other[4 + 2 * i] >> 4;
          palette[i][2] = other[3 + 2 * i] & 15;
        }
      free (other);
    }
  else if (model == TO8)
    choose_palette (picture, w * h);

  columns = rw / 8;
  pixels = alloc (columns * rh);
  fg = alloc (columns * rh);
  bg = alloc (columns * rh);
  convert (picture, w, rx, ry, columns, rh, dither / 100.0, pixels, fg, bg);

  /* Bytes that do not repeat need one more byte per 128. */
  p = file = alloc (35 + 2 * columns * (rh + 2));
  planes = alloc (2 * columns * rh);
  for (int x = 0; x < columns; x++)
    for (int y = 0; y < rh; y++)
      {
        int i = y * columns + x;
        planes[x * rh + y] = pixels[i];
        planes[columns * rh + x * rh + y] = attribute (model, fg[i], bg[i]);
      }
  *p++ = columns;
  *p++ = rh;
  *p++ = (model != MO5) | (model == TO8 ? 0x80 : 0);
  if (model == TO8)
    for (int i = 0; i < 16; i++)
      {
        *p++ = palette[i][2];
        *p++ = palette[i][1] << 4 | palette[i][0];
      }
  p = pack (planes, columns, rh, p);
  p = pack (planes + columns * rh, columns, rh, p);
  save (output, file, p - file);
  printf ("%s: %d x %d, %d bytes\n", output, rw, rh, (int) (p - file));

  if (preview)
    {
      BYTE *rgb = alloc (3 * rw * rh);
      for (int y = 0; y < rh; y++)
        for (int x = 0; x < rw; x++)
          {
            int i = y * columns + x / 8, c = pixels[i] << (x & 7) & 0x80 ? fg[i] : bg[i];
            for (int k = 0; k < 3; k++)
              rgb[3 * (y * rw + x) + k] = level[palette[c][k]];
          }
      write_png (preview, rgb, rw, rh);
    }
  return 0;
}
