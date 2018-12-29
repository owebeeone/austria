//
// The Austria library is copyright (c) Gianni Mariani 2004.
// 
// Grant Of License.  Grants to LICENSEE the non-exclusive right to use the Austria
// library subject to the terms of the LGPL.
// 
// A copy of the license is available in this directory or one may be found at this URL:
//  http://www.gnu.org/copyleft/lesser.txt
// 
/**
 * at_trace.h
 *
 * Support for tracing system or library calls.
 */

#ifndef x_at_trace_h_x
#define x_at_trace_h_x 1

#include "at_thread.h"

#include <iomanip> 

// Austria namespace
namespace at
{

inline std::string getTaskTraceId() {
  std::ostringstream l_strm;
  l_strm << "0x" << std::hex << Task::GetSelfId();
  return l_strm.str();
}


inline std::ostream& printTraceIdArgs(std::ostream& outs) {
  return outs;
}

template <
  typename w_Tp1
>
inline std::ostream& printTraceIdArgs(std::ostream& outs, w_Tp1&& arg) {
  outs << arg;
  return outs;
}

template <
  typename w_Tp1,
  typename w_Tp2,
  typename... w_Tps
>
inline std::ostream& printTraceIdArgs(std::ostream& outs, w_Tp1&& arg1, w_Tp2&& arg2, w_Tps&&... args) {
  outs << arg1 << ", ";
  return printTraceIdArgs(outs, arg2, args...);
}

// ======== Trace =====================================================
/**
 * Trace is a template function that can be used to print the input
 * and output of arbitrary function calls (up to 4 parameters.
 *
 * @return the return value of the function
 */

template <
  typename w_TR,
  typename... w_Tp,
  typename... w_Tactual
>
inline w_TR Trace(
  w_TR (*i_func)(w_Tp... fargs),
  const char * i_str,
  int i_line,
  w_Tactual... i_params
) {
    if (g_tracing) {
      std::ostringstream l_strm;
      l_strm << "- " << getTaskTraceId() << " " << i_str << "( ";
      printTraceIdArgs(l_strm, i_params...) << " ):" << i_line << std::endl;
      std::cerr << l_strm.str();
    }

    w_TR l_result = (*i_func)(i_params...);

    if (g_tracing) {
      std::ostringstream l_strm;
      l_strm << "+ " << getTaskTraceId() << " " << i_str << "( ";
      printTraceIdArgs(l_strm, i_params...) << " ):" << i_line;
      l_strm << " = " << l_result << std::endl;
      std::cerr << l_strm.str();
    }

    return l_result;
}

#if 0

// ======== Trace =====================================================
/**
 * Trace is a template function that can be used to print the input
 * and output of arbitrary function calls (up to 4 parameters.
 *
 * @return the return value of the function
 */


template <
    typename w_TR,
    typename w_T1,
    typename w_T2,
    typename w_T3,
    typename w_T4,
    typename w_Tp1,
    typename w_Tp2,
    typename w_Tp3,
    typename w_Tp4,
    int w_N
>
inline w_TR Trace(
    w_TR ( * i_func )( w_T1, w_T2, w_T3, w_T4 ),
    const char ( & i_str )[w_N],
    int                     i_line,
    w_Tp1                   i_v1,
    w_Tp2                   i_v2,
    w_Tp3                   i_v3,
    w_Tp4                   i_v4
)
{
    if ( g_tracing )
    {
        std::ostringstream l_strm;
        l_strm << "- " << Task::GetSelfId() << " " << i_str << "( "
            << i_v1 << ", "
            << i_v2 << ", "
            << i_v3 << ", "
            << i_v4 << " ):"
        << i_line << std::endl;
        std::cerr << l_strm.str();
    }
    
    w_TR l_result = ( * i_func )( i_v1, i_v2, i_v3, i_v4 );
    
    if ( g_tracing )
    {
        std::ostringstream l_strm;
        l_strm << "+ " << Task::GetSelfId() << " " << i_str << "( "
            << i_v1 << ", "
            << i_v2 << ", "
            << i_v3 << ", "
            << i_v4 << " ):"
        << i_line << " = " << l_result << std::endl;
        std::cerr << l_strm.str();
    }
    
    return l_result;
}


template <
    typename w_TR,
    typename w_T1,
    typename w_T2,
    typename w_T3,
    typename w_Tp1,
    typename w_Tp2,
    typename w_Tp3,
    int w_N
>
inline w_TR Trace(
    w_TR ( * i_func )( w_T1, w_T2, w_T3 ),
    const char ( & i_str )[w_N],
    int                     i_line,
    w_Tp1                   i_v1,
    w_Tp2                   i_v2,
    w_Tp3                   i_v3
)
{
    if ( g_tracing )
    {
        std::ostringstream l_strm;
        l_strm << "- " << Task::GetSelfId() << " " << i_str << "( "
            << i_v1 << ", "
            << i_v2 << ", "
            << i_v3 << " ):"
        << i_line << std::endl;
        std::cerr << l_strm.str();
    }
    
    w_TR l_result = ( * i_func )( i_v1, i_v2, i_v3 );
    
    if ( g_tracing )
    {
        std::ostringstream l_strm;
        l_strm << "+ " << Task::GetSelfId() << " " << i_str << "( "
            << i_v1 << ", "
            << i_v2 << ", "
            << i_v3 << " ):"
        << i_line << " = " << l_result << std::endl;
        std::cerr << l_strm.str();
    }
    
    return l_result;
}

template <
    typename w_TR,
    typename w_T1,
    typename w_T2,
    typename w_Tp1,
    typename w_Tp2,
    int w_N
>
inline w_TR Trace(
    w_TR ( * i_func )( w_T1, w_T2 ),
    const char ( & i_str )[w_N],
    int                     i_line,
    w_Tp1                   i_v1,
    w_Tp2                   i_v2
)
{
    if ( g_tracing )
    {
        std::ostringstream l_strm;
        l_strm << "- " << Task::GetSelfId() << " " << i_str << "( "
            << i_v1 << ", "
            << i_v2 << " ):"
        << i_line << std::endl;
        std::cerr << l_strm.str();
    }
    
    w_TR l_result = ( * i_func )( i_v1, i_v2 );
    
    if ( g_tracing )
    {
        std::ostringstream l_strm;
        l_strm << "+ " << Task::GetSelfId() << " " << i_str << "( "
            << i_v1 << ", "
            << i_v2 << " ):"
        << i_line << " = " << l_result << std::endl;
        std::cerr << l_strm.str();
    }
    
    return l_result;
}

template <
    typename w_TR,
    typename w_T1,
    typename w_Tp1,
    int w_N
>
inline w_TR Trace(
    w_TR ( * i_func )( w_T1 ),
    const char ( & i_str )[w_N],
    int                     i_line,
    w_Tp1                   i_v1
)
{
    if ( g_tracing )
    {
        std::ostringstream l_strm;
        l_strm << "- " << Task::GetSelfId() << " " << i_str << "( "
            << i_v1 << " ):"
        << i_line << std::endl;
        std::cerr << l_strm.str();
    }
    
    w_TR l_result = ( * i_func )( i_v1 );
    
    if ( g_tracing )
    {
        std::ostringstream l_strm;
        l_strm << "+ " << Task::GetSelfId() << " " << i_str << "( "
            << i_v1 << " ):"
        << i_line << " = " << l_result << std::endl;
        std::cerr << l_strm.str();
    }
    
    return l_result;
}
#endif

}; // namespace

#endif // x_at_trace_x

