typedef struct {
    char c;
    unsigned int color;
} ConsoleEntry;

typedef struct {
    int cursorX;
    int cursorY;
    int width;
    int height;
    unsigned int currentColor;
    ConsoleEntry* buffer;
} Console;

static Console globalConsole = {0};

static void console_putchar(Console* console, char c)
{
    int index = console->cursorX + (console->cursorY*console->width);
    
    switch (c)
    {
        case '\n':
        {
            console->cursorX = 0;
            console->cursorY++;
            break;
        }
        
        case '\b':
        {
            console->buffer[index].c = ' ';
            console->buffer[index].color = console->currentColor;
            console->cursorX--;
            break;
        }
        
        default:
        {
            console->buffer[index].c = c;
            console->buffer[index].color = console->currentColor;
            console->cursorX++;
        }
    }
    
    if (console->cursorX >= console->width)
    {
        console->cursorX = 0;
        console->cursorY++;
    }
    
    if (console->cursorX < 0)
    {
        console->cursorX = (console->width - 1);
        console->cursorY--;
    }
}

static void console_print(Console* console, const char* text)
{
    while (*text)
    {
        console_putchar(console, *text++);
    }
}

static void init_console(Console* console)
{
    globalConsole.cursorX = 0;
    globalConsole.cursorY = 0;
    globalConsole.currentColor = 0x00FFFFFF;
    globalConsole.width = 80;
    globalConsole.height = 25;
    int bytes = globalConsole.width*globalConsole.height*sizeof(ConsoleEntry);
    globalConsole.buffer = kernel_alloc(bytes);
}

static void draw_console(VideoBuffer* buffer, Console* console)
{
    gfx_clear_buffer(buffer, 0x00000000);
    
    for (int charY = 0; charY < console->height; charY++)
    {
        for (int charX = 0; charX < console->width; charX++)
        {
            int index = charX + (charY*console->width);
            
            gfx_draw_glyph(buffer, 
                           console->buffer[index].c,
                           charX*GLYPH_WIDTH, charY*GLYPH_HEIGHT, 
                           1, console->buffer[index].color);
        }
    }
    
    gfx_draw_rect(buffer, console->cursorX*GLYPH_WIDTH, console->cursorY*GLYPH_HEIGHT, GLYPH_WIDTH, GLYPH_HEIGHT, 0x00FFFFFF);
}

void console_put_number(Console* console, int number, int base, bool isSigned)
{
    const char* digits = "0123456789ABCDEF";
    
    // prob wont need more than 12, u32 max is 10 digits
    char buf[12];
    char* ptr = &buf[11];
    *ptr = '\0';
    
    unsigned int n;
    if (isSigned && number < 0)
    {
        n = (unsigned int)(-number);
    }
    else
    {
        n = (unsigned int)number;
    }
    
    do
    {
        ptr--;
        *ptr = digits[n % base];
        n /= base;
    } while (n > 0);
    
    if (isSigned && number < 0)
    {
        ptr--;
        *ptr = '-';
    }
    
    if (base == 16)
    {
        ptr--;
        *ptr = 'x';
        ptr--;
        *ptr = '0';
    }
    
    while (*ptr)
    {
        console_putchar(console, *ptr);
        ptr++;
    }
}

void console_printf(Console* console, const char* format, ...)
{
    // TODO: make sure all variables are aligned to the stack (4 bytes)
    int* arg = ((int*)&format) + 1;
    
    while (*format)
    {
        switch (*format)
        {
            case '%':
            {
                format++;
                switch (*format)
                {
                    case 's':
                    case 'S':
                    {
                        console_print(console, (const char*)*arg);
                        arg++;
                        format++;
                        break;
                    }
                    
                    case 'c':
                    case 'C':
                    {
                        console_putchar(console, (char)*arg);
                        arg++;
                        format++;
                        break;
                    }
                    
                    case 'd':
                    case 'D':
                    case 'i':
                    case 'I':
                    {
                        console_put_number(console, (int)*arg, 10, true);
                        arg++;
                        format++;
                        break;
                    }
                    
                    case 'p':
                    case 'x':
                    case 'X':
                    {
                        console_put_number(console, (unsigned int)*arg, 16, false);
                        arg++;
                        format++;
                        break;
                    }
                    
                    break;
                }
                
                break;
            }
            
            default:
            {
                console_putchar(console, *format);
                format++;
                break;
            }
        }
    }
}