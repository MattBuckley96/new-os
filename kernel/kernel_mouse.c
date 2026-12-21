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
