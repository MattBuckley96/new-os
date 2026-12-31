// TODO: Read this: https://jmarlin.github.io/wsbe/

//#include "kernel_font_8x8.h"
#include "kernel_font_8x16.h"

typedef struct {
    int width;
    int height;
    int pitch;
    void* memory;
} VideoBuffer;

// TODO: try and not make this global
static VideoBuffer globalScreen = {0};

static float lerp(int x, int y, float t)
{
    float result = x*(1 - t) + y*t;
    return result;
}

static inline void gfx_draw_pixel(VideoBuffer* buffer, int x, int y, unsigned int color)
{
    if (x < 0 || x >= buffer->width || y < 0 || y >= buffer->height)
    {
        return;
    }
    
#if 1
    unsigned int* pixels = (unsigned int*)buffer->memory;
    int index = x + (y*buffer->width);
    pixels[index] = color;
#endif
    
#if 0
    unsigned int* pixel = (unsigned int*)((unsigned char*)buffer->memory + 
                                          (y*buffer->pitch) + (x*4));
    *pixel = color;
#endif
}

static inline unsigned int gfx_get_pixel(VideoBuffer* buffer, int x, int y)
{
    if (x < 0 || x >= buffer->width || y < 0 || y >= buffer->height)
    {
        return 0; // TODO: maybe make this a very obviously wrong color?
    }
    
    unsigned int* pixels = (unsigned int*)buffer->memory;
    int index = x + (y*buffer->width);
    return pixels[index];
}

static void gfx_draw_glyph(VideoBuffer* buffer, char c,
                           int x, int y, int scale, unsigned int color)
{
    int glyphWidth = GLYPH_WIDTH;
    int glyphHeight = GLYPH_HEIGHT;
    int scaledGlyphWidth = glyphWidth*scale;
    int scaledGlyphHeight = glyphHeight*scale;
    
    for (int row = 0; row < scaledGlyphHeight; row++)
    {
        int glyphY = row / scale;
        unsigned char byte = GLYPH_DATA[(unsigned char)c][glyphY];
        
        for (int bit = 0; bit < scaledGlyphWidth; bit++)
        {
            int glpyhX = bit / scale;
            int bitPos = 7 - glpyhX;
            bool bitIsOne = (byte >> bitPos) & 1;
            
            if (bitIsOne)
            {
                gfx_draw_pixel(buffer, (bit + x), (row + y), color);
            }
        }
    }
}

static void gfx_draw_text(VideoBuffer* buffer, const char* text, 
                          int x, int y, int scale, unsigned int color)
{
    while (*text)
    {
        if (*text == '\n')
        {
            y += GLYPH_HEIGHT*scale;
            x = 0;
            text++;
            continue;
        }
        
        gfx_draw_glyph(buffer, *text++, x, y, scale, color);
        x += GLYPH_WIDTH*scale;
    }
}

static void gfx_draw_rect(VideoBuffer* buffer, int x, int y, 
                          int width, int height, unsigned int color)
{
    // TODO: make this faster?
    for (int rectY = 0; rectY < height; rectY++)
    {
        for (int rectX = 0; rectX < width; rectX++)
        {
            gfx_draw_pixel(buffer, (x + rectX), (y + rectY), color);
        }
    }
}

static void gfx_draw_image(VideoBuffer* buffer, VideoBuffer* image, 
                           int x, int y, float scale)
{
    int scaledImageWidth = image->width*scale;
    int scaledImageHeight = image->height*scale;
    
    for (int scaledY = 0; scaledY < scaledImageHeight; scaledY++)
    {
        for (int scaledX = 0; scaledX < scaledImageWidth; scaledX++)
        {
            int imageX = (scaledX*image->width) / scaledImageWidth;
            int imageY = (scaledY*image->height) / scaledImageHeight;
            
            unsigned int pixel = gfx_get_pixel(image, imageX, imageY);
            
            unsigned char r = pixel;
            unsigned char g = pixel >> 8;
            unsigned char b = pixel >> 16;
            unsigned char a = pixel >> 24;
            
            if (a == 0)
            {
                continue;
            }
            
            unsigned int color = (a << 24) | (r << 16) | (g << 8) | b;
            gfx_draw_pixel(buffer, (x + scaledX), (y + scaledY), color);
        }
    }
}

static void gfx_draw_weird_gradient(VideoBuffer* buffer, 
                                    int blueOffset, int greenOffset)
{
    for (int y = 0; y < buffer->height; y++)
    {
        for (int x = 0; x < buffer->width; x++)
        {
            unsigned char b = (unsigned char)x + blueOffset;
            unsigned char g = (unsigned char)y + greenOffset;
            
            unsigned int color = (g << 8) | b;
            gfx_draw_pixel(buffer, x, y, color);
        }
    }
}

static void gfx_draw_gradient(VideoBuffer* buffer, 
                              int x, int y, int width, int height,
                              unsigned int color1, unsigned int color2)
{
    for (int gradientY = 0; gradientY < height; gradientY++)
    {
        for (int gradientX = 0; gradientX < width; gradientX++)
        {
            unsigned char r1 = (color1 >> 16);
            unsigned char r2 = (color2 >> 16);
            unsigned char g1 = (color1 >> 8);
            unsigned char g2 = (color2 >> 8);
            unsigned char b1 = color1;
            unsigned char b2 = color2;
            
            float gradientValue = (float)gradientX / (float)width;
            
            unsigned char r = lerp(r1, r2, gradientValue);
            unsigned char g = lerp(g1, g2, gradientValue);
            unsigned char b = lerp(b1, b2, gradientValue);
            
            unsigned int color = (r << 16) | (g << 8) | b;
            gfx_draw_pixel(buffer, (x + gradientX), (y + gradientY), color);
        }
    }
}

static void gfx_clear_buffer(VideoBuffer* buffer, unsigned int color)
{
    unsigned int* pixels = (unsigned int*)buffer->memory;
    
    for (int i = 0; i < (buffer->width*buffer->height); i++)
    {
        pixels[i] = color;
    }
}

static void gfx_blit_buffer(VideoBuffer* dest, VideoBuffer* src, int x, int y)
{
    for (int srcY = 0; srcY < src->height; srcY++)
    {
        for (int srcX = 0; srcX < src->width; srcX++)
        {
            unsigned int color = gfx_get_pixel(src, srcX, srcY);
            gfx_draw_pixel(dest, (srcX + x), (srcY + y), color);
        }
    }
}
