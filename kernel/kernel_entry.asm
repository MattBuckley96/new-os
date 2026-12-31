bits 32

section .bss
align 16
kernelStack:
.bottom:
	resb 16 * 1024
.top:

section .text
extern kernel_main

global _start:
_start:
	pop edx ; .pitch
	pop ecx ; .height
	pop ebx ; .width
	pop eax ; .memory

	mov esp, kernelStack.top
	mov ebp, esp

	; frontbuffer
	push eax ; .memory
	push edx ; .pitch
	push ecx ; .height
	push ebx ; .width
	call kernel_main

global lidt
lidt:
    mov eax, [esp + 4]
    lidt [eax]
    sti
    ret

extern exception_handler
extern irq_handler

%macro ISR_NOERR 1
    global isr%1
    isr%1:
		cld
        push long 0
        push long %1
		pushad
		push esp
        call exception_handler
		add esp, 4
		popad
		add esp, 8
		iret
%endmacro

%macro ISR_ERR 1
    global isr%1
    isr%1:
		cld
        push long %1
		pushad
        push esp
        call exception_handler
		add esp, 4
		popad
		add esp, 8
		iret
%endmacro

%macro IRQ 2
    global irq%1
    irq%1:
		cld
        push long 0
        push long %2
		pushad
        push esp
		call irq_handler
		add esp, 4
		popad
		add esp, 8
		iret
%endmacro

ISR_NOERR 0
ISR_NOERR 1
ISR_NOERR 2
ISR_NOERR 3
ISR_NOERR 4
ISR_NOERR 5
ISR_NOERR 6
ISR_NOERR 7
ISR_ERR   8
ISR_NOERR 9
ISR_ERR   10
ISR_ERR   11
ISR_ERR   12
ISR_ERR   13
ISR_ERR   14
ISR_NOERR 15
ISR_NOERR 16
ISR_ERR   17
ISR_NOERR 18
ISR_NOERR 19
ISR_NOERR 20
ISR_NOERR 21
ISR_NOERR 22
ISR_NOERR 23
ISR_NOERR 24
ISR_NOERR 25
ISR_NOERR 26
ISR_NOERR 27
ISR_NOERR 28
ISR_NOERR 29
ISR_ERR   30
ISR_NOERR 31

IRQ 0, 32
IRQ 1, 33
IRQ 2, 34
IRQ 3, 35
IRQ 4, 36
IRQ 5, 37
IRQ 6, 38
IRQ 7, 39
IRQ 8, 40
IRQ 9, 41
IRQ 10, 42
IRQ 11, 43
IRQ 12, 44
IRQ 13, 45
IRQ 14, 46
IRQ 15, 47
