/******************************************************************************

    @file    StateOS: oscore.c
    @author  Rajmund Szymanski
    @date    14.12.2020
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

/* -------------------------------------------------------------------------- */
// force yield system control to the next process now

void port_ctx_switchNow( void )
{
	// the context has the layout of the interrupt frame: pc (as a far pointer), y, x, a, cc
	if (sizeof(fun_t *) < 3) // near functions: call saved pc as a near pointer
	_asm("push  #0");
	_asm("pushw y""\n""pushw x""\n""push  a""\n""push  cc""\n""sim");
	_asm("sub   sp, #10"); // c_lreg, c_y, c_x: not preserved by a called function, only their place in the context
#if HW_TIMER_SIZE // tick-less mode: nano has no timer interrupt, the timers are checked at every switch
	core_tmr_handler();
#endif
	_set_SP(core_tsk_switch(_get_SP()));
	_asm("addw  sp, #10""\n""iret"); // iret restores cc (the lock) of the next task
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
