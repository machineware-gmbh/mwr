/******************************************************************************
 *                                                                            *
 * Copyright (C) 2025 MachineWare GmbH                                        *
 * All Rights Reserved                                                        *
 *                                                                            *
 * This work is licensed under the terms described in the LICENSE file found  *
 * in the root directory of this source tree.                                 *
 *                                                                            *
 ******************************************************************************/

#ifndef MWR_UTILS_PER_THREAD_H
#define MWR_UTILS_PER_THREAD_H

#include <atomic>
#include <mutex>
#include <stdexcept>
#include <thread>
#include <unordered_map>

namespace mwr {

struct per_thread_id {
    typedef std::thread::id id_t;
    id_t operator()() const { return std::this_thread::get_id(); }
};

template <typename T, typename ID = per_thread_id>
class per_thread
{
public:
    typedef typename ID::id_t id_t;

    per_thread() = default;
    per_thread(const per_thread&) = delete;
    per_thread& operator=(const per_thread&) = delete;

    void set(const T& val, id_t id = ID()()) {
        entry& e = lookup_or_insert(id);
        e.value = val;
        e.valid = true;
    }

    void set(T&& val, id_t id = ID()()) {
        entry& e = lookup_or_insert(id);
        e.value = std::move(val);
        e.valid = true;
    }

    T& get(id_t id = ID()()) {
        entry& e = lookup_or_insert(id);
        if (!e.valid) {
            e.value = T();
            e.valid = true;
        }

        return e.value;
    }

    const T& get(id_t id = ID()()) const {
        const entry* e = lookup(id);
        if (e == nullptr || !e->valid)
            throw std::out_of_range("per_thread: no value for this thread");
        return e->value;
    }

    void clear(id_t id = ID()()) {
        entry* e = lookup(id);
        if (e != nullptr)
            e->valid = false;
    }

    bool has_value(id_t id = ID()()) const {
        const entry* e = lookup(id);
        return e != nullptr && e->valid;
    }

    void lock() const { m_mtx.lock(); }
    void unlock() const { m_mtx.unlock(); }
    explicit operator bool() const { return has_value(); }
    operator T() const { return get(); }
    T& operator*() { return get(); }
    const T& operator*() const { return get(); }
    T* operator->() { return &get(); }
    const T* operator->() const { return &get(); }
    void operator=(const T& val) { set(val); }
    void operator=(T&& val) { set(std::move(val)); }
    const T& operator[](id_t id) const { return get(id); }
    T& operator[](id_t id) { return get(id); }

private:
    struct entry {
        const id_t id;
        bool valid;
        T value;

        explicit entry(id_t i): id(i), valid(false), value() {}
    };

    mutable std::recursive_mutex m_mtx;
    mutable std::atomic<entry*> m_last{ nullptr };
    std::unordered_map<id_t, entry> m_storage;

    entry* lookup(id_t id) const {
        entry* last = m_last.load(std::memory_order_acquire);
        if (last != nullptr && last->id == id)
            return last;

        std::lock_guard<std::recursive_mutex> lock(m_mtx);
        auto it = m_storage.find(id);
        if (it == m_storage.end())
            return nullptr;

        entry* e = const_cast<entry*>(&it->second);
        m_last.store(e, std::memory_order_release);
        return e;
    }

    entry& lookup_or_insert(id_t id) {
        entry* e = lookup(id);
        if (e != nullptr)
            return *e;

        std::lock_guard<std::recursive_mutex> lock(m_mtx);
        e = &m_storage.try_emplace(id, id).first->second;
        m_last.store(e, std::memory_order_release);
        return *e;
    }
};

} // namespace mwr

#endif
