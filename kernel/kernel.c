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
#include "kernel_gui.c"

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

typedef enum {
    CURSOR_STATE_NONE,
    CURSOR_STATE_DRAGGING,
} CursorState;

void kernel_main(VideoBuffer screen)
{
    globalScreen = screen;
    
    init_interrupts();
    init_mouse();
    
    // HACK: fake the keyboard irq so that mouse doesnt complain
    install_irq(1, keyboard_interrupt_handler);
    
    globalDesktop = screen;
    globalDesktop.memory = kernel_alloc(screen.width*screen.height*4);
    globalActiveWindowId = -1;
    
    VideoBuffer cursorIcon = {0};
    cursorIcon.width = CURSOR_ICON_WIDTH;
    cursorIcon.height = CURSOR_ICON_HEIGHT;
    cursorIcon.memory = (void*)CURSOR_ICON_DATA;
    
    for (int i = 0; i < 3; i++)
    {
        gui_create_window(400, 300, "Window");
    }
    
    int lastCursorX = globalMouseX;
    int lastCursorY = globalMouseY;
    
    CursorState cursorState = CURSOR_STATE_NONE;
    
    while (true)
    {
        // update cursor
        switch (cursorState)
        {
            case CURSOR_STATE_NONE:
            {
                if (globalMouseState & 0x1)
                {
                    for (int id = 0; id < globalWindowCount; id++)
                    {
                        Rect rect = gui_get_window_rect(id);
                        if (gui_is_point_in_rect(globalMouseX, globalMouseY, rect))
                        {
                            globalActiveWindowId = id;
                        }
                        else
                        {
                            if (globalActiveWindowId == id)
                            {
                                globalActiveWindowId = -1;
                            }
                        }
                    }
                    
                    if (globalActiveWindowId != -1)
                    {
                        Rect menuRect = gui_get_window_menu_rect(globalActiveWindowId);
                        if (gui_is_point_in_rect(globalMouseX, globalMouseY, menuRect))
                        {
                            cursorState = CURSOR_STATE_DRAGGING;
                        }
                    }
                }
                break;
            }
            
            case CURSOR_STATE_DRAGGING:
            {
                if (globalActiveWindowId != -1)
                {
                    Window* window = &globalWindows[globalActiveWindowId];
                    int dx = globalMouseX - lastCursorX;
                    int dy = globalMouseY - lastCursorY;
                    window->x += dx;
                    window->y += dy;
                }
                
                // if let go, stop
                if (!(globalMouseState & 0x1))
                {
                    cursorState = CURSOR_STATE_NONE;
                }
                break;
            }
        }
        
        lastCursorX = globalMouseX;
        lastCursorY = globalMouseY;
        
        // draw background
        gfx_clear_buffer(&globalDesktop, 0x00000000);
        
        // draw windows
        for (int id = 0; id < globalWindowCount; id++)
        {
            if (globalActiveWindowId != id)
            {
                gui_draw_window(&globalDesktop, id);
            }
        }
        
        gui_draw_window(&globalDesktop, globalActiveWindowId);
        
        // draw cursor
        gfx_draw_image(&globalDesktop, &cursorIcon, globalMouseX, globalMouseY, 1);
        
        unsigned int* screenPixels = (unsigned int*)screen.memory;
        unsigned int* desktopPixels = (unsigned int*)globalDesktop.memory;
        for (int i = 0; i < screen.width*screen.height; i++)
        {
            screenPixels[i] = desktopPixels[i];
        }
    }
    
    asm volatile("hlt");
}
