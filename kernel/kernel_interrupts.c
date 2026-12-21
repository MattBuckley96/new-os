#include "kernel_interrupts.h"

#pragma pack(push, 1)

typedef struct {
    unsigned short offsetLow;
    unsigned short segment;
    unsigned char zero;
    unsigned char flags;
    unsigned short offsetHigh;
} IdtEntry;

typedef struct {
    unsigned short size;
    void* offset;
} IdtDesc;

typedef struct {
    unsigned int edi;
    unsigned int esi;
    unsigned int ebp;
    unsigned int esp;
    unsigned int ebx;
    unsigned int edx;
    unsigned int ecx;
    unsigned int eax;
    unsigned int vector;
    unsigned int errorCode;
    unsigned int eip; 
    unsigned int cs;
    unsigned int eflags;
} InterruptFrame;

#pragma pack(pop)

typedef void (*IrqHandler)(InterruptFrame* frame);

static IdtEntry globalIdt[256];
static IrqHandler globalIrqHandlers[16];

static void set_interrupt_gate(int vector, void* offset, 
                               unsigned char flags)
{
    globalIdt[vector].offsetLow = (unsigned int)offset;
    globalIdt[vector].offsetHigh = ((unsigned int)offset >> 16);
    globalIdt[vector].segment = 0x08;
    globalIdt[vector].zero = 0;
    globalIdt[vector].flags = flags;
}

static void init_interrupts(void)
{
    // PIC stuff
    outb(0x20, 0x11);
    outb(0xa0, 0x11);
    
    outb(0x21, 0x20);
    outb(0xa1, 0x28);
    
    outb(0x21, 0x04);
    outb(0xa1, 0x02);
    
    outb(0x21, 0x01);
    outb(0xa1, 0x01);
    
    outb(0x21, 0x0);
    outb(0xa1, 0x0);
    
    set_interrupt_gate(0, isr0, 0x8E);
    set_interrupt_gate(1, isr1, 0x8E);
    set_interrupt_gate(2, isr2, 0x8E);
    set_interrupt_gate(3, isr3, 0x8E);
    set_interrupt_gate(4, isr4, 0x8E);
    set_interrupt_gate(5, isr5, 0x8E);
    set_interrupt_gate(6, isr6, 0x8E);
    set_interrupt_gate(7, isr7, 0x8E);
    set_interrupt_gate(8, isr8, 0x8E);
    set_interrupt_gate(9, isr9, 0x8E);
    set_interrupt_gate(10, isr10, 0x8E);
    set_interrupt_gate(11, isr11, 0x8E);
    set_interrupt_gate(12, isr12, 0x8E);
    set_interrupt_gate(13, isr13, 0x8E);
    set_interrupt_gate(14, isr14, 0x8E);
    set_interrupt_gate(15, isr15, 0x8E);
    set_interrupt_gate(16, isr16, 0x8E);
    set_interrupt_gate(17, isr17, 0x8E);
    set_interrupt_gate(18, isr18, 0x8E);
    set_interrupt_gate(19, isr19, 0x8E);
    set_interrupt_gate(20, isr20, 0x8E);
    set_interrupt_gate(21, isr21, 0x8E);
    set_interrupt_gate(22, isr22, 0x8E);
    set_interrupt_gate(23, isr23, 0x8E);
    set_interrupt_gate(24, isr24, 0x8E);
    set_interrupt_gate(25, isr25, 0x8E);
    set_interrupt_gate(26, isr26, 0x8E);
    set_interrupt_gate(27, isr27, 0x8E);
    set_interrupt_gate(28, isr28, 0x8E);
    set_interrupt_gate(29, isr29, 0x8E);
    set_interrupt_gate(30, isr30, 0x8E);
    set_interrupt_gate(31, isr31, 0x8E);
    
    set_interrupt_gate(32, irq0, 0x8E);
    set_interrupt_gate(33, irq1, 0x8E);
    set_interrupt_gate(34, irq2, 0x8E);
    set_interrupt_gate(35, irq3, 0x8E);
    set_interrupt_gate(36, irq4, 0x8E);
    set_interrupt_gate(37, irq5, 0x8E);
    set_interrupt_gate(38, irq6, 0x8E);
    set_interrupt_gate(39, irq7, 0x8E);
    set_interrupt_gate(40, irq8, 0x8E);
    set_interrupt_gate(41, irq9, 0x8E);
    set_interrupt_gate(42, irq10, 0x8E);
    set_interrupt_gate(43, irq11, 0x8E);
    set_interrupt_gate(44, irq12, 0x8E);
    set_interrupt_gate(45, irq13, 0x8E);
    set_interrupt_gate(46, irq14, 0x8E);
    set_interrupt_gate(47, irq15, 0x8E);
    
    IdtDesc desc = {0};
    desc.size = (sizeof(IdtEntry) * 256) - 1;
    desc.offset = &globalIdt;
    lidt(&desc);
}

static const char* exeptionMessages[] = {
    "Division by zero",
    "Debug",
    "Non maskable interrupt",
    "Breakpoint",
    "Overflow",
    "Out of bounds",
    "Invalid opcode",
    "No coprocessor",
    "Double fault",
    "Coprocessor segment overrun",
    "Bad TSS",
    "Segment not present",
    "Stack fault",
    "General protection fault",
    "Page fault",
    "Reserved",
    "Coprocessor fault",
    "Alignment fault",
    "Machine check",
    "Reserved",
    "Reserved",
    "Reserved",
    "Reserved",
    "Reserved",
    "Reserved",
    "Reserved",
    "Reserved",
    "Reserved",
    "Reserved",
    "Reserved",
    "Reserved",
    "Reserved",
};

void exception_handler(InterruptFrame* frame)
{
    gfx_clear_buffer(&globalScreen, 0x00FF0000);
    
    const char* message = exeptionMessages[frame->vector];
    gfx_draw_text(&globalScreen, message, 0, 0, 4, 0x00FFFFFF);
    
    // TODO: better error messages
    
    asm volatile("cli; hlt");
    while (true);
}

void irq_handler(InterruptFrame* frame)
{
    int index = frame->vector - 32;
    
    if (index < 16 && globalIrqHandlers[index])
    {
        globalIrqHandlers[index](frame);
    }
    
    if (index >= 8)
    {
        outb(0xA0, 0x20);
    }
    outb(0x20, 0x20);
}

static void install_irq(int irq, IrqHandler handler)
{
    if (irq < 16)
    {
        globalIrqHandlers[irq] = handler;
    }
}
