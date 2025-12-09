// SPDX-License-Identifier: MIT
// Copyright (C) 2025 Chloe Eather

#ifndef CEE_COMMON_MTQUEUE_H_
#define CEE_COMMON_MTQUEUE_H_

#include <deque>
#include <mutex>

namespace cee {
template<typename T, typename Alloc = std::allocator<T>>
class mtqueue {
public:
	using iterator = std::deque<T, Alloc>::iterator;
	using const_iterator = std::deque<T, Alloc>::const_iterator;
	using reverse_iterator = std::deque<T, Alloc>::reverse_iterator;
	using const_reverse_iterator = std::deque<T, Alloc>::const_reverse_iterator;

public:
	mtqueue() = default;

	explicit mtqueue(const Alloc &a)
	 : m_Queue(a)
	{}

	explicit mtqueue(std::size_t n, const Alloc &a = Alloc())
	 : m_Queue(n, a)
	{}

	mtqueue(std::size_t n, const T &v, const Alloc &a = Alloc())
	 : m_Queue(n, v, a)
	{}

	mtqueue(const mtqueue& other)
	requires std::copy_constructible<T>
	 : m_Queue(other.m_Queue)
	{}

	mtqueue(mtqueue&& other)
	requires std::move_constructible<T>
	 : m_Queue(std::move(other.m_Queue))
	{}

	mtqueue(const mtqueue& other, const Alloc &a)
	 : m_Queue(other, a)
	{}

	mtqueue(mtqueue&& other, const Alloc &a)
	 : m_Queue(std::move(other), a)
	{}

	mtqueue(std::initializer_list<T> l, const Alloc &a = Alloc())
	 : m_Queue(l, a)
	{}

	template<typename InputIt>
	requires std::input_iterator<InputIt>
	mtqueue(InputIt first, InputIt last, const Alloc &a)
	 : m_Queue(first, last, a)
	{}

	~mtqueue() = default;

	mtqueue& operator=(const mtqueue& other)
	requires std::copyable<T>
	{
		std::scoped_lock lock(m_Mutex);
		m_Queue = other.m_Queue;
		return *this;
	}

	mtqueue& operator=(mtqueue&& other)
	requires std::movable<T>
	{
		std::scoped_lock lock(m_Mutex);
		m_Queue = std::move(other.m_Queue);
		return *this;
	}

	iterator begin()
	{
		std::scoped_lock lock(m_Mutex);
		return m_Queue.begin();
	}
	iterator end()
	{
		std::scoped_lock lock(m_Mutex);
		return m_Queue.end();
	}
	const_iterator begin() const
	{
		std::scoped_lock lock(m_Mutex);
		return m_Queue.begin();
	}
	const_iterator end() const
	{
		std::scoped_lock lock(m_Mutex);
		return m_Queue.end();
	}
	const_iterator cbegin() const
	{
		std::scoped_lock lock(m_Mutex);
		return m_Queue.cbegin();
	}
	const_iterator cend() const
	{
		std::scoped_lock lock(m_Mutex);
		return m_Queue.cend();
	}
	reverse_iterator rbegin()
	{
		std::scoped_lock lock(m_Mutex);
		return m_Queue.rbegin();
	}
	reverse_iterator rend()
	{
		std::scoped_lock lock(m_Mutex);
		return m_Queue.rend();
	}
	const_reverse_iterator rbegin() const
	{
		std::scoped_lock lock(m_Mutex);
		return m_Queue.rbegin();
	}
	const_reverse_iterator rend() const
	{
		std::scoped_lock lock(m_Mutex);
		return m_Queue.rend();
	}
	const_reverse_iterator crbegin() const
	{
		std::scoped_lock lock(m_Mutex);
		return m_Queue.crbegin();
	}
	const_reverse_iterator crend() const
	{
		std::scoped_lock lock(m_Mutex);
		return m_Queue.crend();
	}

	std::size_t size() const noexcept
	{
		std::scoped_lock lock(m_Mutex);
		return m_Queue.size();
	}

	std::size_t max_size() const noexcept
	{
		std::scoped_lock lock(m_Mutex);
		return m_Queue.max_size();
	}

	void resize(std::size_t n)
	{
		std::scoped_lock lock(m_Mutex);
		m_Queue.resize(n);
	}

	void resize(std::size_t n, const T& v)
	{
		std::scoped_lock lock(m_Mutex);
		m_Queue.resize(n, v);
	}

	void shrink_to_fit() noexcept
	{
		std::scoped_lock lock(m_Mutex);
		m_Queue.shrink_to_fit();
	}

	bool empty() noexcept
	{
		std::scoped_lock lock(m_Mutex);
		return m_Queue.empty();
	}

	T& operator[](std::size_t i) noexcept
	{
		std::scoped_lock lock(m_Mutex);
		return m_Queue[i];
	}

	T& at(std::size_t i)
	{
		std::scoped_lock lock(m_Mutex);
		return m_Queue.at(i);
	}

	const T& at(std::size_t i) const
	{
		std::scoped_lock lock(m_Mutex);
		return m_Queue.at(i);
	}

	T& front() noexcept
	{
		std::scoped_lock lock(m_Mutex);
		return m_Queue.front();
	}

	const T& front() const noexcept
	{
		std::scoped_lock lock(m_Mutex);
		return m_Queue.front();
	}

	T& back() noexcept
	{
		std::scoped_lock lock(m_Mutex);
		return m_Queue.back();
	}

	const T& back() const noexcept
	{
		std::scoped_lock lock(m_Mutex);
		return m_Queue.back();
	}

	void push_front(const T& v)
	{
		std::scoped_lock lock(m_Mutex);
		m_Queue.push_front(v);
	}

	template<typename... Args>
	T& emplace_front(Args&&... args)
	{
		std::scoped_lock lock(m_Mutex);
		return m_Queue.emplace_front(std::forward<Args...>(args)...);
	}

	T& push_front(T&& v)
	{
		std::scoped_lock lock(m_Mutex);
		return m_Queue.emplace_front(std::move(v));
	}

	void push_back(const T& v)
	{
		std::scoped_lock lock(m_Mutex);
		m_Queue.push_back(v);
	}

	template<typename... Args>
	T& emplace_back(Args&&... args)
	{
		std::scoped_lock lock(m_Mutex);
		return m_Queue.emplace_back(std::forward<Args...>(args)...);
	}

	T& push_back(T&& v)
	{
		std::scoped_lock lock(m_Mutex);
		return m_Queue.emplace_back(std::move(v));
	}

	T pop_front()
	{
		std::scoped_lock lock(m_Mutex);
		auto v = std::move(m_Queue.front());
		m_Queue.pop_front();
		return v;
	}

	T pop_back()
	{
		std::scoped_lock lock(m_Mutex);
		auto v = std::move(m_Queue.back());
		m_Queue.pop_back();
		return v;
	}

	template<typename... Args>
	iterator emplace(const_iterator pos, Args&&... args)
	{
		std::scoped_lock lock(m_Mutex);
		return m_Queue.emplace(pos, std::forward<Args...>(args)...);
	}

	iterator insert(const_iterator pos, const T& v)
	{
		std::scoped_lock lock(m_Mutex);
		return m_Queue.insert(pos, v);
	}

	iterator insert(const_iterator pos, T&& v)
	{
		std::scoped_lock lock(m_Mutex);
		return m_Queue.insert(pos, std::move(v));
	}

	iterator insert(const_iterator pos, std::initializer_list<T> l)
	{
		std::scoped_lock lock(m_Mutex);
		return m_Queue.insert(pos, l);
	}

	iterator insert(const_iterator pos, std::size_t n, const T& v)
	{
		std::scoped_lock lock(m_Mutex);
		return m_Queue.insert(pos, n, v);
	}

	template<typename InputIt>
	requires std::input_iterator<InputIt>
	iterator insert(const_iterator pos, InputIt first, InputIt last)
	{
		std::scoped_lock lock(m_Mutex);
		return m_Queue.insert(pos, first, last);
	}

	iterator erase(const_iterator pos)
	{
		std::scoped_lock lock(m_Mutex);
		return m_Queue.erase(pos);
	}

	void swap(mtqueue& other) noexcept
	{
		std::scoped_lock lock(m_Mutex, other.m_Mutex);
		m_Queue.swap(other.m_Queue);
	}

	void clear() noexcept
	{
		std::scoped_lock lock(m_Mutex);
		m_Queue.clear();
	}

private:
	std::deque<T, Alloc> m_Queue;
	std::mutex m_Mutex;
};
}

#endif

