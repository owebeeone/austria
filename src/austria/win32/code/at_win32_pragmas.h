//
// The Austria library is copyright (c) Gianni Mariani 2004.
// 
// Grant Of License.  Grants to LICENSEE the non-exclusive right to use the Austria
// library subject to the terms of the LGPL.
// 
// A copy of the license is available in this directory or one may be found at this URL:
//      http://www.gnu.org/copyleft/lesser.txt
// 


/**
*  at_win32_pragmas.h
*
*/


#ifndef x_at_win32_pragmas_h_x
#define x_at_win32_pragmas_h_x 1

#if defined(WIN32) || defined(_WIN32)
#define os_assert(A)    ::ExitProcess(-2)
#define os_abort(A)     ::ExitProcess(-2)
#else
#define os_assert(A)    assert(A)
#define os_abort(A)     abort(A)
#endif

#ifndef I_DONT_WANT_ANNOYING_WARNINGS
#define I_DONT_WANT_ANNOYING_WARNINGS 1
#endif

#if I_DONT_WANT_ANNOYING_WARNINGS
// Disable annoying warnings
// conversion from '__w64 int' to 'at::SizeMem', possible loss of data
#pragma warning (disable:4244)
// no override available for virtual member function
#pragma warning (disable:4266)
// conversion from 'size_t' to 'int', possible loss of data
#pragma warning (disable:4267)
// conversion from 'int' to 'UINT', signed/unsigned mismatch
#pragma warning (disable:4245)
// local variable is initialized but not referenced
#pragma warning (disable:4189)
// unreferenced inline function has been removed
#pragma warning (disable:4514)
// conversion from 'int' to 'unsigned short', possible loss of data
#pragma warning (disable:4242)
// assignment within conditional expression
#pragma warning (disable:4706)
// qualifier applied to reference type; ignored
#pragma warning (disable:4181)
// enumerate 'xxx' in switch of enum 'xxxx' is not handled
#pragma warning (disable:4062)
// '!=' : signed/unsigned mismatch
#pragma warning (disable:4389)
// '<' : signed/unsigned mismatch
#pragma warning (disable:4018)
// '>=' : expression is always true
#pragma warning (disable:4296)
// no function prototype given: converting '()' to '(void)'
#pragma warning (disable:4255)
// 'fnmatch' : uses old-style declarator
#pragma warning (disable:4131)
// truncation from 'at::AtomicExchangeablePointer' to 'LONG'
#pragma warning (disable:4302)
#endif  // !defined(I_DONT_WANT_ANNOYING_WARNINGS) || I_DONT_WANT_ANNOYING_WARNINGS

#endif  // x_at_win32_pragmas_h_x