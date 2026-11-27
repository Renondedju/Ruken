#include "Resources/ResourceLoadNotification.hpp"

USING_RUKEN_NAMESPACE

ResourceLoadNotification::ResourceLoadNotification(RkBool const in_triggered) noexcept
{
	if (in_triggered)
		Trigger();
}

// ReSharper disable once CppMemberFunctionMayBeConst
//
// Trigger is non const on purpose, this makes it so that having a
// const references to the object allows to wait for it but not trigger it.
RkVoid ResourceLoadNotification::Trigger(std::exception_ptr const& in_exception) noexcept
{
	m_exception = in_exception;

	// Must be called after assignments for thread safety
	SignalConsume();
}

ResourceLoadNotification::Awaiter ResourceLoadNotification::operator co_await() const noexcept
{
	return ResourceLoadNotification::Awaiter {
		ManualResetEvent::operator co_await(),
		*this
	};
}

void ResourceLoadNotification::Awaiter::await_resume() const
{
	if (owner.m_exception)
		std::rethrow_exception(owner.m_exception);
}
