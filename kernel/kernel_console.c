typedef struct {
    char c;
    unsigned int color;
} ConsoleEntry;

typedef enum {
    CONSOLE_STATE_PROMPT,
    CONSOLE_STATE_INPUT,
    CONSOLE_STATE_OUTPUT,
} ConsoleState;

typedef struct {
    int cursorX;
    int cursorY;
    int width;
    int height;
    unsigned int currentColor;
    ConsoleEntry* buffer;
    ConsoleState state;
    int maxInputLength;
    int inputLength;
    unsigned int inputPos;
    char* input;
} Console;

static const char* globalCommands[] = {
    "clear",
    "help",
    "shutdown",
};

#define ARRAY_LENGTH(array) (sizeof((array))/sizeof((array)[0]))

static int compare_strings(const char* a, const char* b)
{
    while (*a && *b && *a == *b)
    {
        a++;
        b++;
    }
    
    int result = ((int)*a) - ((int)*b);
    return result;
}

static int string_length(const char* string)
{
    int result = 0;
    while (*string)
    {
        string++;
        result++;
    }
    return result;
}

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
            console->cursorX--;
            index = console->cursorX + (console->cursorY*console->width);
            console->buffer[index].c = ' ';
            console->buffer[index].color = console->currentColor;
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
    
    if (console->cursorY >= console->height)
    {
        for (int y = 0; y < console->height; y++)
        {
            for (int x = 0; x < console->width; x++)
            {
                int index = x + (y*console->width);
                int indexAbove = x + ((y - 1)*console->width);
                console->buffer[indexAbove] = console->buffer[index];
            }
        }
        
        console->cursorY = console->height - 1;
        for (int x = 0; x < console->width; x++)
        {
            int index = x + (console->cursorY*console->width);
            console->buffer[index].c = ' ';
            console->buffer[index].color = console->currentColor;
        }
    }
}

static void console_print(Console* console, const char* text)
{
    while (*text)
    {
        console_putchar(console, *text++);
    }
}

static void console_put_number(Console* console, int number, int base, bool isSigned)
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

static void console_printf(Console* console, const char* format, ...)
{
    // TODO: make sure all variables are actually aligned to the stack (4 bytes)
    int* arg = ((int*)&format) + 1;
    
    char* args;
    __builtin_va_start(args, format); // needed for this to work with optimizations on, why?
    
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
                    
                    case 'u':
                    case 'U':
                    {
                        console_put_number(console, (unsigned int)*arg, 10, false);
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

static void clear_console(Console* console)
{
    for (int i = 0; i < console->width*console->height; i++)
    {
        console->buffer[i].c = ' ';
        console->buffer[i].color = console->currentColor;
    }
    console->cursorX = 0;
    console->cursorY = 0;
}

static void init_console(Console* console)
{
    console->cursorX = 0;
    console->cursorY = 0;
    console->currentColor = 0x00FFFFFF;
    console->width = 80;
    console->height = 25;
    int bytes = console->width*console->height*sizeof(ConsoleEntry);
    console->buffer = kernel_alloc(bytes);
    console->state = CONSOLE_STATE_PROMPT;
    console->maxInputLength = 128;
    console->inputPos = 0;
    console->input = kernel_alloc(console->maxInputLength*sizeof(char));
    clear_console(console);
}

static void update_console(Console* console)
{
    switch (console->state)
    {
        case CONSOLE_STATE_PROMPT:
        {
            console_printf(console, "[Console]# ");
            console->state = CONSOLE_STATE_INPUT;
            break;
        }
        
        case CONSOLE_STATE_INPUT:
        {
            char c = keyboard_get_char();
            while (c > 0)
            {
                if (c == '\n')
                {
                    console_putchar(console, c);
                    console->input[console->inputPos] = '\0';
                    console->state = CONSOLE_STATE_OUTPUT;
                    break;
                }
                
                if (c == '\b')
                {
                    int backSpaceCount = 0;
                    
                    if (globalIsCtrlDown)
                    {
                        // remove leading whitespace
                        while (console->input[console->inputPos - 1] == ' ')
                        {
                            if (console->inputPos > 0)
                            {
                                console->inputPos--;
                                console->input[console->inputPos] = 0;
                                console_putchar(console, c);
                            }
                            else
                            {
                                break;
                            }
                        }
                        
                        int i;
                        for (i = console->inputPos; i >= 0; i--)
                        {
                            if (console->input[i] == ' ')
                            {
                                if (i > 0)
                                {
                                    backSpaceCount--;
                                }
                                break;
                            }
                            backSpaceCount++;
                        }
                    }
                    else
                    {
                        backSpaceCount = 1;
                    }
                    
                    for (int i = 0; i < backSpaceCount; i++)
                    {
                        if (console->inputPos > 0)
                        {
                            console->inputPos--;
                            console->input[console->inputPos] = 0;
                            console_putchar(console, c);
                        }
                    }
                }
                else
                {
                    if (console->inputPos < console->maxInputLength)
                    {
                        console->input[console->inputPos++] = c;
                    }
                    console_putchar(console, c);
                }
                
                c = keyboard_get_char();
                
            }
            
            // check for highlight
            for (int commandIndex = 0; commandIndex < ARRAY_LENGTH(globalCommands); commandIndex++)
            {
                if (compare_strings(console->input, globalCommands[commandIndex]) == 0)
                {
                    for (int i = 0 ; i <= string_length(globalCommands[commandIndex]); i++)
                    {
                        int index = (console->cursorX - i) + (console->cursorY*console->width);
                        console->buffer[index].color = 0x00FFFFFF;
                    }
                    break;
                }
                else
                {
                    for (int i = 0; i <= console->inputPos; i++)
                    {
                        int index = (console->cursorX - i) + (console->cursorY*console->width);
                        console->buffer[index].color = console->currentColor;
                    }
                }
            }
            
            break;
        }
        
        case CONSOLE_STATE_OUTPUT:
        {
            if (console->inputPos > 0)
            {
                if (compare_strings(console->input, "clear") == 0)
                {
                    clear_console(console);
                } 
                else if (compare_strings(console->input, "shutdown") == 0)
                {
                    outw(0x604, 0x2000);
                }
                else if (compare_strings(console->input, "help") == 0)
                {
                    console_printf(console, "Available commands:\n");
                    
                    console->currentColor = 0x00FFFFFF;
                    for (int i = 0; i < ARRAY_LENGTH(globalCommands); i++)
                    {
                        console_printf(console, "%s\n", globalCommands[i]);
                    }
                }
                else
                {
                    console_printf(console, "%s: huh?\n", console->input);
                }
            }
            
            // clear input
            for (int i = 0; i < console->maxInputLength; i++)
            {
                console->input[i] = 0;
            }
            console->inputPos = 0;
            console->currentColor = 0x00BEBEBE;
            
            console->state = CONSOLE_STATE_PROMPT;
            break;
        }
    }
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
