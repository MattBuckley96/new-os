typedef _Bool bool;
#define true 1
#define false 0

// NOTE: needed for clang
void* memset(void* address, int value, unsigned int size)
{
    unsigned char* memory = (unsigned char*)address;
    
    for (unsigned int i = 0; i < size; i++)
    {
        memory[i] = (unsigned char)value;
    }
    
    return address;
}

static unsigned char inb(unsigned short port)
{
    unsigned char result;
    asm volatile("inb %1, %0" : "=a"(result) : "Nd"(port));
    return result;
}

static void outb(unsigned short port, unsigned char value)
{
    asm volatile("outb %0, %1" : : "a"(value), "Nd"(port));
}

static void ata_wait_bsy_rdy(void)
{
    for (int i = 0; i < 4; i++)
    {
        inb(0x3F6);
    }
    while (inb(0x1F7) & 0x80); // wait for BSY
    while (!(inb(0x1F7) & 0x40)); // wait for RDY
}

static void read_sectors(unsigned int address, void* buffer, unsigned int count)
{
    // select the drive
    ata_wait_bsy_rdy();
    outb(0x1F6, 0xE0 | ((address >> 24) & 0x0F));
    
    ata_wait_bsy_rdy();
    outb(0x1F2, count);
    outb(0x1F3, (unsigned char)address);
    outb(0x1F4, (unsigned char)(address >> 8));
    outb(0x1F5, (unsigned char)(address >> 16));
    outb(0x1F7, 0x20);
    
    unsigned short* out = (unsigned short*)buffer;
    
    for (int i = 0; i < count; i++)
    {
        // wait for DRQ to set
        while (!(inb(0x1F7) & 0x08));
        
        int wordsToCopy = 256;
        asm volatile("rep insw" : "+D"(out), "+c"(wordsToCopy) : "d"(0x1F0) : "memory");
        
        out += wordsToCopy;
    }
}

#include "kernel_gfx.c"
#include "kernel_interrupts.c"
#include "kernel_image.h"

typedef struct {
    int x;
    int y;
    const char* title;
    VideoBuffer buffer;
} Window;

void draw_window(Window* window)
{
    int windowBorderPx = 4;
    
    int windowTotalWidth = window->buffer.width + (windowBorderPx*2);
    
    // draw the menu bar
    int windowMenuBarWidth = windowTotalWidth;
    int windowMenuBarHeight = 24;
    int windowMenuBarX = window->x;
    int windowMenuBarY = window->y;
    
    // 0x0086CED2
#if 0
    draw_rect(&globalScreen,
              windowMenuBarX, windowMenuBarY,
              windowMenuBarWidth, windowMenuBarHeight,
              0x0086CED2);
#endif
    
#if 1
    draw_gradient(&globalScreen,
                  windowMenuBarX, windowMenuBarY,
                  windowMenuBarWidth, windowMenuBarHeight,
                  0x00FF00FF, 0x00FFFF00);
#endif
    
    draw_text(&globalScreen,
              window->title,
              windowMenuBarX + windowBorderPx + 2,
              windowMenuBarY + 4,
              2,
              0x00FFFFFF);
    
    // draw the window frame
    int windowFrameX = window->x;
    int windowFrameY = window->y + windowMenuBarHeight;
    int windowFrameWidth = windowTotalWidth;
    int windowFrameHeight = window->buffer.height + (windowBorderPx*2);
    
#if 1
    draw_rect(&globalScreen,
              windowFrameX, windowFrameY,
              windowFrameWidth, windowFrameHeight,
              0x00AAAAAA);
#endif
    
#if 0
    draw_rect(&globalScreen,
              (windowMenuBarX + windowMenuBarWidth) - windowBorderPx - 16,
              windowMenuBarY + 4,
              16, 16,
              0x00AAAAAA);
#endif
    
    int windowBufferX = windowFrameX + windowBorderPx;
    int windowBufferY = windowFrameY + windowBorderPx;
    
    unsigned int* windowPixels = (unsigned int*)window->buffer.memory;
    unsigned int* screenPixels = (unsigned int*)globalScreen.memory;
    
    // TODO: make a blit function later?
    for (int y = 0; y < window->buffer.height; y++)
    {
        for (int x = 0; x < window->buffer.width; x++)
        {
            int screenIndex = ((windowBufferX + x) + 
                               ((windowBufferY + y)*globalScreen.width));
            int windowIndex = x + (y*window->buffer.width);
            
            screenPixels[screenIndex] = windowPixels[windowIndex];
        }
    }
}

void kernel_main(VideoBuffer screen)
{
    globalScreen = screen;
    
    init_interrupts();
    
    Window window = {0};
    window.title = "Test Window";
    window.buffer.width = 400;
    window.buffer.height = 300;
    window.buffer.memory = (void*)0x100000;
    window.x = 100;
    window.y = 100;
    
    clear_buffer(&window.buffer, 0x00FFFFFF);
    draw_window(&window);
    
    while (true)
    {
        asm volatile("hlt");
    }
}
