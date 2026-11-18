#pragma once

#include "Core/JobSystem/Awaitables/Primitives/WhenAll.hpp"
#include "Core/Meta/TupleLikeCallable.hpp"
#include "Core/Meta/TupleLike.hpp"

#include <ranges>
#include <concepts>

BEGIN_RUKEN_NAMESPACE

#pragma region Helpers

/// @brief Checks if the lambda type TFunction is valid for a ParallelForEach call.
template <typename TFunction, typename TRange>
concept ParallelForEachInvocable = std::ranges::range<TRange> && // TRange must be a range
	( // And must either be invocable as is, or using std::apply if the values of TRange is a tuple-like object
		std::invocable   <TFunction, std::ranges::range_value_t<TRange>&> ||
		TupleLikeCallable<TFunction, std::ranges::range_value_t<TRange>>
	);

template <std::ranges::range TRange, ParallelForEachInvocable<TRange> TFunction, RkBool TTupleLike>
struct ParallelForEachAwaitableImpl;

template <std::ranges::range TRange, ParallelForEachInvocable<TRange> TFunction>
struct ParallelForEachAwaitableImpl<TRange, TFunction, true>
{
	// TODO: c++26 apply_result
	using Type = decltype(std::apply(std::declval<TFunction>(), std::declval<std::ranges::range_value_t<TRange>>()));
};

template <std::ranges::range TRange, ParallelForEachInvocable<TRange> TFunction>
struct ParallelForEachAwaitableImpl<TRange, TFunction, false>
{
	using Type = std::invoke_result_t<TFunction, std::ranges::range_value_t<TRange>&>;
};

template <std::ranges::range TRange, ParallelForEachInvocable<TRange> TFunction>
using ParallelForEachAwaitable = ParallelForEachAwaitableImpl<TRange, TFunction, TupleLike<std::ranges::range_value_t<TRange>>>::Type;

#pragma endregion

/**
 * Invokes in_function for each value in in_value_container and waits for all the returned awaitables.
 *
 * @tparam TRange             Value container type. Must be a sized range.
 * @tparam TFunction          Method to invoke for each value in in_value_container. Must return an awaitable.
 * @param  in_value_container Value container.
 * @param  in_function		  Method to invoke for each value in in_value_container. Must return an awaitable.
 * @return An awaitable that returns a vector of the results.
 */
template <std::ranges::sized_range TRange, typename TFunction>
	requires AwaitableTraits<ParallelForEachAwaitable<TRange, TFunction>>::await_result_void
SyncTask<> ParallelForeach(TRange const& in_value_container, TFunction&& in_function) noexcept
{
	if (std::ranges::size(in_value_container) == 0)
		co_return;

	// Constructing awaitables
	std::vector<ParallelForEachAwaitable<TRange, TFunction>> awaitables {std::ranges::size(in_value_container)};
	for (auto const& [value, awaitable] : std::views::zip(in_value_container, awaitables))
	{
		if constexpr (TupleLike<decltype(value)> && TupleLikeCallable<TFunction, decltype(value)>)
			awaitable = std::apply(in_function, value);
		else
			awaitable = in_function(value);
	}

	// And waiting for all of them to complete
	co_await WhenAll(awaitables);
}

/**
 * Invokes in_function for each value in in_value_container and waits for all the returned awaitables.
 *
 * @tparam TRange             Value container type. Must be a sized range.
 * @tparam TFunction          Method to invoke for each value in in_value_container. Must return an awaitable.
 * @param  in_value_container Value container.
 * @param  in_function		  Method to invoke for each value in in_value_container. Must return an awaitable.
 * @return An awaitable that returns a vector of the results.
 */
template <std::ranges::sized_range TRange, typename TFunction>
	requires AwaitableTraits<ParallelForEachAwaitable<TRange, TFunction>>::await_result_void
SyncTask<> ParallelForeach(TRange& in_value_container, TFunction&& in_function) noexcept
{
	if (std::ranges::size(in_value_container) == 0)
		co_return;

	// Constructing awaitables
	std::vector<ParallelForEachAwaitable<TRange, TFunction>> awaitables {std::ranges::size(in_value_container)};
	for (auto [value, awaitable] : std::views::zip(in_value_container, awaitables))
	{
		if constexpr (TupleLike<decltype(value)> && TupleLikeCallable<TFunction, decltype(value)>)
			awaitable = std::apply(in_function, value);
		else
			awaitable = in_function(value);
	}

	// And waiting for all of them to complete
	co_await WhenAll(awaitables);
}

/**
 * Invokes in_function for each value in in_value_container and waits for all the returned awaitables.
 *
 * @tparam TRange             Value container type. Must be a sized range.
 * @tparam TFunction          Method to invoke for each value in in_value_container. Must return an awaitable.
 * @param  in_value_container Value container.
 * @param  in_function		  Method to invoke for each value in in_value_container. Must return an awaitable.
 * @return An awaitable that returns a vector of the results.
 */
template <std::ranges::sized_range TRange, typename TFunction>
	requires (!AwaitableTraits<ParallelForEachAwaitable<TRange, TFunction>>::await_result_void)
auto ParallelForeach(TRange const& in_value_container, TFunction&& in_function) noexcept ->
	SyncTask<std::vector<
		typename AwaitableTraits<ParallelForEachAwaitable<TRange, TFunction>>::AwaitResult
	>>
{
	if (std::ranges::size(in_value_container) == 0)
		co_return {};

	// Constructing awaitables
	std::vector<ParallelForEachAwaitable<TRange, TFunction>> awaitables {std::ranges::size(in_value_container)};
	for (auto const& [value, awaitable] : std::views::zip(in_value_container, awaitables))
	{
		if constexpr (TupleLike<decltype(value)> && TupleLikeCallable<TFunction, decltype(value)>)
			awaitable = std::forward<ParallelForEachAwaitable<TRange, TFunction>>(std::apply(in_function, value));
		else
			awaitable = std::forward<ParallelForEachAwaitable<TRange, TFunction>>(in_function(value));
	}

	// And waiting for all of them to complete
	co_return std::move(co_await WhenAll(awaitables));
}

/**
 * Invokes in_function for each value in in_value_container and waits for all the returned awaitables.
 *
 * @tparam TRange             Value container type. Must be a sized range.
 * @tparam TFunction          Method to invoke for each value in in_value_container. Must return an awaitable.
 * @param  in_value_container Value container.
 * @param  in_function		  Method to invoke for each value in in_value_container. Must return an awaitable.
 * @return An awaitable that returns a vector of the results.
 */
template <std::ranges::sized_range TRange, typename TFunction>
	requires (!AwaitableTraits<ParallelForEachAwaitable<TRange, TFunction>>::await_result_void)
auto ParallelForeach(TRange& in_value_container, TFunction&& in_function) noexcept ->
	SyncTask<std::vector<
		typename AwaitableTraits<ParallelForEachAwaitable<TRange, TFunction>>::AwaitResult
	>>
{
	if (std::ranges::size(in_value_container) == 0)
		co_return {};

	// Constructing awaitables
	std::vector<ParallelForEachAwaitable<TRange, TFunction>> awaitables {std::ranges::size(in_value_container)};
	for (auto [value, awaitable] : std::views::zip(in_value_container, awaitables))
	{
		if constexpr (TupleLike<decltype(value)> && TupleLikeCallable<TFunction, decltype(value)>)
			awaitable = std::forward<ParallelForEachAwaitable<TRange, TFunction>>(std::apply(in_function, value));
		else
			awaitable = std::forward<ParallelForEachAwaitable<TRange, TFunction>>(in_function(value));
	}

	// And waiting for all of them to complete
	co_return std::move(co_await WhenAll(awaitables));
}

END_RUKEN_NAMESPACE