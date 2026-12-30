#define KEYBOARD_BUFFER_SIZE 32

static char globalKeyboardBuffer[KEYBOARD_BUFFER_SIZE];
static int globalKeyboardBufferHeadIndex;
static int globalKeyboardBufferTailIndex;
static bool globalIsShiftDown;
static bool globalIsAltDown;
static bool globalIsCtrlDown;
static bool globalIsWindowKeyDown;
static unsigned char globalScancode;

static void keyboard_interrupt_handler(InterruptFrame* frame)
{
    static const char lowercase[] = {
        0,    27, '1', '2',  '3',  '4', '5',  '6',
        '7',  '8', '9', '0',  '-',  '=', '\b', '\t',
        'q',  'w', 'e', 'r',  't',  'y', 'u',  'i',
        'o',  'p', '[', ']',  '\n',  0,  'a',  's',
        'd',  'f', 'g', 'h',  'j',  'k', 'l',  ';',
        '\'', '`',  0,  '\\', 'z',  'x', 'c',  'v',
        'b',  'n', 'm', ',',  '.',  '/',  0,   '*',
        0,   ' ',
    };
    
    static const char uppercase[] = {
        0,    27, '!', '@',  '#',  '$', '%',  '^',
        '&',  '*', '(', ')',  '_',  '+', '\b', '\t',
        'Q',  'W', 'E', 'R',  'T',  'Y', 'U',  'I',
        'O',  'P', '{', '}',  '\n',  0,  'A',  'S',
        'D',  'F', 'G', 'H',  'J',  'K', 'L',  ':',
        '"',  '~',  0,  '|',  'Z',  'X', 'C',  'V',
        'B',  'N', 'M', '<',  '>',  '?',  0,   '*',
        0,   ' ',
    };
    
    unsigned char byte = inb(0x60);
    unsigned char scancode = byte & 0x7F;
    unsigned char press = byte & 0x80;
    
    globalScancode = scancode;
    
    if (scancode >= sizeof(lowercase))
    {
        // HACK : keep the window key
        if (scancode != 91)
        {
            return;
        }
    }
    
    switch (scancode)
    {
        case 42: // shift
        {
            if (press == 0)
            {
                globalIsShiftDown = true;
            }
            else
            {
                globalIsShiftDown = false;
            }
            break;
        }
        
        case 56: // left alt
        {
            if (press == 0)
            {
                globalIsAltDown = true;
            }
            else
            {
                globalIsAltDown = false;
            }
            break;
        }
        
        case 29: // ctrl
        {
            if (press == 0)
            {
                globalIsCtrlDown = true;
            }
            else
            {
                globalIsCtrlDown = false;
            }
            break;
        }
        
        case 91: // windows key
        {
            if (press == 0)
            {
                globalIsWindowKeyDown = true;
            }
            else
            {
                globalIsWindowKeyDown = false;
            }
            break;
        }
        
        default:
        {
            if (press == 0)
            {
                const char* charTable = lowercase;
                if (globalIsShiftDown)
                {
                    charTable = uppercase;
                }
                
                globalKeyboardBuffer[globalKeyboardBufferHeadIndex] = charTable[scancode];
                globalKeyboardBufferHeadIndex = ((globalKeyboardBufferHeadIndex + 1) 
                                                 % KEYBOARD_BUFFER_SIZE);
                break;
            }
        }
    }
    
}

static void init_keyboard(void)
{
    for (int i = 0; i < KEYBOARD_BUFFER_SIZE; i++)
    {
        globalKeyboardBuffer[i] = 0;
    }
    globalKeyboardBufferHeadIndex = 0;
    globalKeyboardBufferTailIndex = 0;
    globalIsShiftDown = false;
    globalIsAltDown = false;
    
    inb(0x60); // flush the buffer
    install_irq(1, keyboard_interrupt_handler);
}

static char keyboard_get_char(void)
{
    if (globalKeyboardBufferHeadIndex == globalKeyboardBufferTailIndex)
    {
        return 0;
    }
    
    char result = globalKeyboardBuffer[globalKeyboardBufferTailIndex];
    globalKeyboardBufferTailIndex = ((globalKeyboardBufferTailIndex + 1) 
                                     % KEYBOARD_BUFFER_SIZE);
    return result;
}
