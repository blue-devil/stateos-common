/******************************************************************************

    @file    StateOS: oscore.c
    @author  Rajmund Szymanski
    @date    02.11.2022
    @brief   StateOS port file for STM8 uC.

 ******************************************************************************

   Copyright (c) 2018-2022 Rajmund Szymanski. All rights reserved.

   Permission is hereby granted, free of charge, to any person obtaining a copy
   of this software and associated documentation files (the "Software"), to
   deal in the Software without restriction, including without limitation the
   rights to use, copy, modify, merge, publish, distribute, sublicense, and/or
   sell copies of the Software, and to permit persons to whom the Software is
   furnished to do so, subject to the following conditions:

   The above copyright notice and this permission notice shall be included
   in all copies or substantial portions of the Software.

   THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS
   OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
   FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL
   THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
   LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING
   FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS
   IN THE SOFTWARE.

 ******************************************************************************/

#include "oskernel.h"

#ifndef __SDCCCALL
#define __SDCCCALL 0 // before sdcc 4.2: all arguments on the stack
#endif

/* -------------------------------------------------------------------------- */

void *_get_SP( void ) __naked
{
	__asm

	ldw    x, sp
#ifdef __SDCC_MODEL_LARGE
	addw   x, #3
	retf
#else
	addw   x, #2
	ret
#endif

	__endasm;
}

/* -------------------------------------------------------------------------- */

void _set_SP( void *sp ) __naked
{
	(void) sp;

	__asm

#ifdef __SDCC_MODEL_LARGE
	pop    a
#endif
	popw   y
#if __SDCCCALL == 0
	popw   x
	ldw    sp, x
	pushw  x
#else // sdcccall(1): sp in x
	ldw    sp, x
#endif
	pushw  y
#ifdef __SDCC_MODEL_LARGE
	push   a
	retf
#else
	ret
#endif

	__endasm;
}

/* -------------------------------------------------------------------------- */

lck_t _get_CC( void ) __naked
{
	__asm

	push   cc
	pop    a
#ifdef __SDCC_MODEL_LARGE
	retf
#else
	ret
#endif

	__endasm;
}

/* -------------------------------------------------------------------------- */

void _set_CC( lck_t cc ) __naked
{
	(void) cc;

	__asm

#if __SDCCCALL == 0
#ifdef __SDCC_MODEL_LARGE
	ld     a, (4, sp)
#else
	ld     a, (3, sp)
#endif
#endif // sdcccall(1): cc in a
	push   a
	pop    cc
#ifdef __SDCC_MODEL_LARGE
	retf
#else
	ret
#endif

	__endasm;
}

/* -------------------------------------------------------------------------- */
// force yield system control to the next process now

void port_ctx_switchNow( void ) __naked
{
	__asm

	; the context has the layout of the interrupt frame: pc (as a far pointer), y, x, a, cc
#ifndef __SDCC_MODEL_LARGE
	push   #0
#endif
	pushw  y
	pushw  x
	push   a
	push   cc
	sim
#if HW_TIMER_SIZE // tick-less mode: nano has no timer interrupt, the timers are checked at every switch
#ifdef __SDCC_MODEL_LARGE
	callf  _core_tmr_handler
#else
	call   _core_tmr_handler
#endif
#endif
	ldw    x, sp
#if __SDCCCALL == 0
	pushw  x
#endif
#ifdef __SDCC_MODEL_LARGE
	callf  _core_tsk_switch
#else
	call   _core_tsk_switch
#endif
#if __SDCCCALL == 0
	addw   sp, #2
#endif
	ldw    sp, x
	iret                           ; restores cc (the lock) of the next task

	__endasm;
}

/* -------------------------------------------------------------------------- */

void core_tsk_flip( void *sp )
{
	_set_SP((char *)sp - 1);
#if OS_TASK_EXIT == 0
	core_tsk_loop();
#else
	core_tsk_exec();
#endif
}

/* -------------------------------------------------------------------------- */
