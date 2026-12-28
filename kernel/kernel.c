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

static unsigned int rdtsc(void)
{
    unsigned int high;
    unsigned int low;
    
    asm volatile("rdtsc" : "=a"(low), "=d"(high) :: "memory");
    
    unsigned int result = low;
    return result;
}

#define ALIGN_UP(n, align) ((n) + ((align) - 1) & ~((align) - 1)) 

static void* kernel_alloc(unsigned int size)
{
    static void* start = (void*)0x100000;
    static void* pos = (void*)0x100000;
    void* result = pos;
    
    unsigned int alignedSize = ALIGN_UP(size, 4); // TODO: see if this needs to be 8
    pos += alignedSize;
    
    return result;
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

static unsigned short inw(unsigned short port)
{
    unsigned short result;
    asm volatile("inw %1, %0" : "=a"(result) : "Nd"(port));
    return result;
}

static void outw(unsigned short port, unsigned short value)
{
    asm volatile("outw %0, %1" : : "a"(value), "Nd"(port));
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

static void disk_read_sectors(unsigned int address, void* buffer, unsigned int count)
{
    // select the drive
    ata_wait_bsy_rdy();
    //outb(0x1F6, 0xE0 | ((address >> 24) & 0x0F));
    outb(0x1F6, 0xF0 | ((address >> 24) & 0x0F));
    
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
#include "kernel_mouse.c"
#include "kernel_keyboard.c"
#include "kernel_gui.c"
#include "kernel_console.c"

void kernel_main(VideoBuffer screen)
{
    globalScreen = screen;
    
    init_interrupts();
    init_keyboard();
    init_mouse();
    
    // HACK: fake the keyboard irq so that mouse doesnt complain
    install_irq(1, keyboard_interrupt_handler);
    
    gui_init_desktop(&globalDesktop, screen.width, screen.height);
    
    // console
    Console console = {0};
    init_console(&console);
    unsigned int window = gui_create_window(console.width*GLYPH_WIDTH,
                                            console.height*GLYPH_HEIGHT,
                                            "Console");
    VideoBuffer* windowBuffer = gui_get_window_buffer(window);
    console.currentColor = 0x00BEBEBE;
    
    while (true)
    {
        update_console(&console);
        draw_console(windowBuffer, &console);
        
        gui_update_desktop(&globalDesktop);
        
        unsigned int cyclesBefore = rdtsc();
        gui_draw_desktop(&globalDesktop);
        
        unsigned int* screenPixels = (unsigned int*)screen.memory;
        unsigned int* desktopPixels = (unsigned int*)globalDesktop.screen.memory;
        for (int i = 0; i < screen.width*screen.height; i++)
        {
            screenPixels[i] = desktopPixels[i];
        }
        
        unsigned int cyclesAfter = rdtsc();
        unsigned int elapsed = cyclesAfter - cyclesBefore;
#if 0
        for (int i = 0; i < console.width*console.height; i++)
        {
            console.buffer[i].c = ' ';
            console.buffer[i].color = console.currentColor;
            console.cursorX = 0;
            console.cursorY = 0;
        }
        console_printf(&console, "Copy speed: %uM cycles\n", (elapsed/1000/1000));
#endif
    }
    
    asm volatile("hlt");
}
