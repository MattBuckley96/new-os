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
#include "kernel_cursor.h"

typedef struct {
    int x;
    int y;
    const char* title;
    VideoBuffer buffer;
} Window;

typedef struct {
    int x;
    int y;
    int width;
    int height;
} Rect;

static Rect get_window_menu_rect(Window* window)
{
    int windowBorderPx = 4;
    
    // draw the menu bar
    Rect rect = {0};
    rect.x = window->x;
    rect.y = window->y;
    rect.width = window->buffer.width + (windowBorderPx*2);
    rect.height = 24;
    return rect;
}

static void draw_window(VideoBuffer* buffer, Window* window)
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
    draw_rect(buffer,
              windowMenuBarX, windowMenuBarY,
              windowMenuBarWidth, windowMenuBarHeight,
              0x0086CED2);
#endif
    
#if 1
    draw_gradient(buffer,
                  windowMenuBarX, windowMenuBarY,
                  windowMenuBarWidth, windowMenuBarHeight,
                  0x00FF00FF, 0x00FFFF00);
#endif
    
    draw_text(buffer,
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
    draw_rect(buffer,
              windowFrameX, windowFrameY,
              windowFrameWidth, windowFrameHeight,
              0x00AAAAAA);
#endif
    
#if 0
    draw_rect(buffer,
              (windowMenuBarX + windowMenuBarWidth) - windowBorderPx - 16,
              windowMenuBarY + 4,
              16, 16,
              0x00AAAAAA);
#endif
    
    int windowBufferX = windowFrameX + windowBorderPx;
    int windowBufferY = windowFrameY + windowBorderPx;
    
    // TODO: make a blit function later?
    for (int y = 0; y < window->buffer.height; y++)
    {
        for (int x = 0; x < window->buffer.width; x++)
        {
            unsigned int color = get_pixel(&window->buffer, x, y);
            draw_pixel(buffer, (x + windowBufferX), (y + windowBufferY), color);
        }
    }
}

static int globalMouseState;
static int globalMouseX = 0;
static int globalMouseY = 0;

static void mouse_interrupt_handler(InterruptFrame* frame)
{
    static unsigned char packetXMove;
    static unsigned char packetYMove;
    
    unsigned char status = inb(0x64);
    if (!(status & 0x20))
    {
        return;
    }
    
    static int cycle = 0;
    
    switch (cycle)
    {
        case 0:
        {
            globalMouseState = inb(0x60);
            cycle++;
            break;
        }
        
        case 1:
        {
            packetXMove = inb(0x60);
            cycle++;
            break;
        }
        
        case 2:
        {
            packetYMove = inb(0x60);
            cycle = 0;
            
            int dx = packetXMove - ((globalMouseState << 4) & 0x100);
            int dy = packetYMove - ((globalMouseState << 3) & 0x100);
            
            globalMouseX += dx;
            globalMouseY -= dy;
            
            // TODO: move this bounds check somewhere else?
            if (globalMouseX < 0) globalMouseX = 0;
            if (globalMouseX >= globalScreen.width) globalMouseX = globalScreen.width;
            if (globalMouseY < 0) globalMouseY = 0;
            if (globalMouseY >= globalScreen.height) globalMouseY = globalScreen.height;
            
            break;
        }
    }
}

static void init_mouse(void)
{
    // enable port
    outb(0x64, 0xA8);
    
    // set interrupt in status
    outb(0x64, 0x20);
    unsigned char status = inb(0x60) | 0b10;
    outb(0x64, 0x60);
    outb(0x60, status);
    
    // enable data reporting
    outb(0x64, 0xD4);
    outb(0x60, 0xF4);
    while (inb(0x60) != 0xFA); // TODO: dont hang here
    
    install_irq(12, mouse_interrupt_handler);
    globalMouseX = 0;
    globalMouseY = 0;
}

void keyboard_interrupt_handler(InterruptFrame* frame)
{
    inb(0x60);
}

void kernel_main(VideoBuffer screen)
{
    globalScreen = screen;
    
    init_interrupts();
    init_mouse();
    
    // HACK: fake the keyboard irq so that mouse doesnt complain
    install_irq(1, keyboard_interrupt_handler);
    
    VideoBuffer desktop = screen;
    desktop.memory = (void*)0x100000;
    
    VideoBuffer cursor = {0};
    cursor.width = CURSOR_WIDTH;
    cursor.height = CURSOR_HEIGHT;
    cursor.memory = (void*)CURSOR_DATA;
    
    Window window = {0};
    window.title = "Test Window";
    window.buffer.width = 400;
    window.buffer.height = 300;
    window.buffer.memory = (void*)desktop.memory + (desktop.width*desktop.height*4);
    window.x = 100;
    window.y = 100;
    
    clear_buffer(&window.buffer, 0x00FFFFFF);
    draw_text(&window.buffer, "This is a test.", 0, 0, 2, 0x00000000);
    
    int lastMouseX = globalMouseX;
    int lastMouseY = globalMouseY;
    bool windowDragging = false; // TODO: please eventually get rid of this
    
    while (true)
    {
        if (globalMouseState & 1)
        {
            Rect menubar = get_window_menu_rect(&window);
            if (globalMouseX >= menubar.x && globalMouseX < (menubar.x + menubar.width) &&
                globalMouseY >= menubar.y && globalMouseY < (menubar.y + menubar.height))
            {
                windowDragging = true;
            }
        }
        
        if (windowDragging)
        {
            int dx = (globalMouseX - lastMouseX);
            int dy = (globalMouseY - lastMouseY);
            window.x += dx;
            window.y += dy;
        }
        
        if (!(globalMouseState & 1))
        {
            windowDragging = false;
        }
        
        lastMouseX = globalMouseX;
        lastMouseY = globalMouseY;
        
        clear_buffer(&desktop, 0x00000000);
        draw_window(&desktop, &window);
        
        draw_image(&desktop, &cursor, globalMouseX, globalMouseY, 1);
        
        unsigned int* screenPixels = (unsigned int*)screen.memory;
        unsigned int* desktopPixels = (unsigned int*)desktop.memory;
        for (int i = 0; i < desktop.width*desktop.height; i++)
        {
            screenPixels[i] = desktopPixels[i];
        }
    }
    
    asm volatile("hlt");
}
