#include "k2_internal.h"

// ---- The line interrupt. The driver walks the list; see irq in k2drv.asm, which
// knows the layout of K2Line, 10 bytes.

void drv_lines(void);               // glue.s

void line_write(K2Line * at, char line, far_t reg, const void * data, char len)
{
	at->row = 2 * line;
	at->reg = (unsigned)reg;
	at->data = data;
	at->len = len;
	at->half = 0;
}

void line_end(K2Line * at)
{
	at->row = -1;
}

void lines_show(const K2Line * list)
{
	arg_far(0, (far_t)list);
	drv_lines();
}
