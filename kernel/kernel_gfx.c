#include "kernel_font.h"

typedef struct {
    int width;
    int height;
    void* memory;
} VideoBuffer;

// TODO: try and not make this global
static VideoBuffer globalScreen;

static float lerp(int x, int y, float t)
{
    float result = x*(1 - t) + y*t;
    return result;
}

static void draw_glyph(VideoBuffer* framebuffer, char c,
                       int x, int y, int scale, unsigned int color)
{
    int glyphWidth = GLYPH_WIDTH;
    int glyphHeight = GLYPH_HEIGHT;
    int scaledGlyphWidth = glyphWidth*scale;
    int scaledGlyphHeight = glyphHeight*scale;
    
    unsigned int* pixels = (unsigned int*)framebuffer->memory;
    for (int row = 0; row < scaledGlyphHeight; row++)
    {
        int glyphY = row / scale;
        unsigned char byte = GLYPH_DATA[c][glyphY];
        
        for (int bit = 0; bit < scaledGlyphWidth; bit++)
        {
            int glpyhX = bit / scale;
            //int bitPos = (glyphWidth - (glpyhX));
            int bitPos = glpyhX;
            bool bitIsOne = (byte >> bitPos) & 1;
            
            if (bitIsOne)
            {
                int pixelIndex = (bit + x) + ((row + y)*framebuffer->width);
                pixels[pixelIndex] = color;
            }
        }
    }
}

static void draw_text(VideoBuffer* framebuffer, const char* text, 
                      int x, int y, int scale, unsigned int color)
{
    int xoffset = 0;
    
    while (*text)
    {
        if (*text == '\n')
        {
            y += 10*scale;
            x = 0;
            text++;
            continue;
        }
        
        draw_glyph(framebuffer, *text++, x, y, scale, color);
        x += 8*scale;
    }
}

static void draw_rect(VideoBuffer* buffer, int x, int y, 
                      int width, int height, unsigned int color)
{
    unsigned int* pixels = (unsigned int*)buffer->memory;
    
    for (int rectY = 0; rectY < height; rectY++)
    {
        for (int rectX = 0; rectX < width; rectX++)
        {
            int pixelIndex = (x + rectX) + ((y + rectY)*buffer->width);
            pixels[pixelIndex] = color;
        }
    }
}

static void draw_image(VideoBuffer* buffer, VideoBuffer* image, 
                       int x, int y, int scale)
{
    int scaledImageWidth = image->width*scale;
    int scaledImageHeight = image->height*scale;
    unsigned int* videoBufferPixels = (unsigned int*)buffer->memory;
    unsigned int* imagePixels = (unsigned int*)image->memory;
    
    for (int scaledY = 0; scaledY < scaledImageHeight; scaledY++)
    {
        for (int scaledX = 0; scaledX < scaledImageWidth; scaledX++)
        {
            int videoIndex = (x + scaledX) + ((y + scaledY)*buffer->width);
            
            int imageX = (scaledX*image->width) / scaledImageWidth;
            int imageY = (scaledY*image->height) / scaledImageHeight;
            int imageIndex = imageX + (imageY*image->width);
            
            unsigned int pixel = imagePixels[imageIndex];
            
            unsigned char r = pixel;
            unsigned char g = pixel >> 8;
            unsigned char b = pixel >> 16;
            unsigned char a = pixel >> 24;
            
            if (a == 0)
            {
                continue;
            }
            
            unsigned int color = (a << 24) | (r << 16) | (g << 8) | b;
            videoBufferPixels[videoIndex] = color;
        }
    }
}

static void draw_weird_gradient(VideoBuffer* buffer, 
                                int blueOffset, int greenOffset)
{
    unsigned int* pixels = (unsigned int*)buffer->memory;
    
    for (int y = 0; y < buffer->height; y++)
    {
        for (int x = 0; x < buffer->width; x++)
        {
            int pixelIndex = x + (y*buffer->width);
            
            unsigned char b = (unsigned char)x + blueOffset;
            unsigned char g = (unsigned char)y + greenOffset;
            
            unsigned int color = (g << 8) | b;
            pixels[pixelIndex] = color;
        }
    }
}

static void draw_gradient(VideoBuffer* buffer, 
                          int x, int y, int width, int height,
                          unsigned int color1, unsigned int color2)
{
    unsigned int* pixels = (unsigned int*)buffer->memory;
    
    for (int gradientY = 0; gradientY < height; gradientY++)
    {
        for (int gradientX = 0; gradientX < width; gradientX++)
        {
            int pixelIndex = (x + gradientX) + ((y + gradientY)*buffer->width);
            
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
            pixels[pixelIndex] = color;
        }
    }
}

static void clear_buffer(VideoBuffer* buffer, unsigned int color)
{
    unsigned int* pixels = (unsigned int*)buffer->memory;
    
    for (int i = 0; i < (buffer->width*buffer->height); i++)
    {
        pixels[i] = color;
    }
}
