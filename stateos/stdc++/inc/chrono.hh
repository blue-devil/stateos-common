/******************************************************************************

    @file    StateOS: chrono.hh
    @author  Rajmund Szymanski
    @date    08.11.2025
    @brief   This file contains definitions for StateOS.

 ******************************************************************************

   Copyright (c) 2018-2025 Rajmund Szymanski. All rights reserved.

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

#ifndef __STATEOS_CHRONO_HH
#define __STATEOS_CHRONO_HH

#include "inc/osclock.h"
#include <bits/chrono.h>

namespace std
{
	namespace chrono
	{
		struct systick
		{
			using rep        = cnt_t;
			using period     = ratio<1, OS_FREQUENCY>;
			using duration   = chrono::duration<rep, period>;
			using time_point = chrono::time_point<systick>;

			static constexpr bool is_steady = true;

			static
			time_point now() noexcept
			{
				return time_point(duration(::sys_time()));
			}

		private:
			// rounded up to whole ticks: a delay is never shorter than requested
			template<class Rep, class Period> static constexpr
			intmax_t ticks( const chrono::duration<Rep, Period>& _time )
			{
				return duration_cast<chrono::duration<intmax_t, period>>(_time).count() +
				      (duration_cast<chrono::duration<intmax_t, period>>(_time) < _time ? 1 : 0);
			}
			// a positive delay of at least INFINITE ticks, or one whose conversion to ticks (ticks) would overflow intmax_t
			template<class Rep, class Period> static constexpr
			bool infinite( const chrono::duration<Rep, Period>& _time )
			{
				using CR = typename common_type<Rep, intmax_t>::type;
				using CF = ratio_divide<Period, period>;
				using CP = typename common_type<chrono::duration<intmax_t, period>, chrono::duration<Rep, Period>>::type::period;
				using CT = ratio_divide<Period, CP>;
				return static_cast<CR>(_time.count()) > static_cast<CR>(INTMAX_MAX / (CF::num > CT::num ? CF::num : CT::num)) ||
				       static_cast<CR>(_time.count()) / static_cast<CR>(CF::den) >= static_cast<CR>((static_cast<uintmax_t>(INFINITE) < static_cast<uintmax_t>(INTMAX_MAX) ? static_cast<intmax_t>(INFINITE) : INTMAX_MAX) / CF::num);
			}
		public:
			// negative delay: IMMEDIATE, delay out of range: INFINITE
			template<class Rep, class Period> static constexpr
			rep count( const chrono::duration<Rep, Period>& _delay )
			{
				return _delay <= _delay.zero() ? IMMEDIATE : infinite(_delay) || static_cast<uintmax_t>(ticks(_delay)) >= INFINITE ? INFINITE : static_cast<rep>(ticks(_delay));
			}

			// a time point as the system time: counted from the system time now (a past time point: now, timeout at once; a time point
			// farther than CNT_LIMIT ticks: cut to CNT_LIMIT ticks, the kernel would take it as the past); steady_clock and system_clock
			// count from the system start (chrono.cc), so their time points are compared with sys_time(), other clocks through now()
			template<class Clock, class Duration> static
			rep until( const chrono::time_point<Clock, Duration>& _time )
			{
				return is_same<Clock, systick>::value || is_same<Clock, steady_clock>::value || is_same<Clock, system_clock>::value ?
				       since(::sys_time(), _time.time_since_epoch()) : after(::sys_time(), count(_time - Clock::now()));
			}

			static constexpr
			rep count( const rep _delay ) { return _delay; }

			static constexpr
			rep until( const rep _time )  { return _time; }
		private:
			// a delay from _now as the system time, cut to CNT_LIMIT ticks
			static constexpr
			rep after( const rep _now, const rep _delay ) { return static_cast<rep>(_now + (_delay < CNT_LIMIT ? _delay : CNT_LIMIT)); }

			// a time point since the system start, as the delay from _now
			template<class Rep, class Period> static constexpr
			rep since( const rep _now, const chrono::duration<Rep, Period>& _time )
			{
				return after(_now, _time <= _time.zero() ? IMMEDIATE : infinite(_time) ? INFINITE : ticks(_time) <= static_cast<intmax_t>(_now) ? IMMEDIATE :
				                   count(chrono::duration<intmax_t, period>(ticks(_time) - static_cast<intmax_t>(_now))));
			}
		};
	}		// namespace chrono
}			// namespace std

//-----------------------------------------------------------------------------

struct ostime_t // the members of ::timespec, an aggregate also before C++17 (libstdc++ creates __gthread_time_t{tv_sec, tv_nsec})
{
	::time_t tv_sec;
	long     tv_nsec;

	cnt_t to_ticks() const
	{
		auto sec  = std::chrono::seconds(tv_sec);
		auto nsec = std::chrono::nanoseconds(tv_nsec);
		// an absolute time of system_clock (the same epoch as systick)
		return std::chrono::systick::until(std::chrono::time_point<std::chrono::system_clock, std::chrono::nanoseconds>(sec + nsec));
	}
};

#endif//__STATEOS_CHRONO_HH
