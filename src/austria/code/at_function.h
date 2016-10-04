#ifndef x_at_function_h_x
#define x_at_function_h_x

#include "at_net.h"
#include <string>
#include <sstream>

namespace at
{

/**
 * Wraps a pointer to a functor and provides accessor functor methods.
 * This is useful for wrapping pointers of non-copyable objects
 * for use in algorithm functions (e.g. std::for_each).
 */
template <typename T>
struct FunctorPointer {

	FunctorPointer(T functorPtr)
		: functorPtr(functorPtr) {}

	template <typename P>
	auto operator()(P parameter) {
		return (*functorPtr)(parameter);
	}

	template <typename P, typename Q>
	auto operator()(P parameter1, Q parameter2) {
		return (*functorPtr)(parameter1, parameter2);
	}
private:
	T functorPtr;
};

/**
 * Creator of FunctorPointer for convenience.
 */
template <typename T>
FunctorPointer<T> toFunctorPointer(T functorPtr) {
	return FunctorPointer<T>(functorPtr);
}

} // namespace at

#endif // #ifndef x_at_function_h_x
