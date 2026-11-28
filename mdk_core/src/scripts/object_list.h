#pragma once

// ============================================================================
// object_list.h -- the runtime's objects, in tick order, each at an address
// that never moves while it lives.
//
// WHY NOT A std::deque<MdkObject>. The port held the objects in a deque by
// value so a pointer to one (a leader, a linked object, a chute, a target)
// stays valid, and a removed object (C# Objects.Remove) stayed in its slot
// for ever: the deque cannot drop an element from its middle without moving
// the rest. Upstream's C++ holds them by shared_ptr (origin/main
// src/game/scripts/ScriptRuntime.h, `Objects`), so a removed object is freed
// once nothing points at it. Every bolt, missile and explosion a level fires
// is an object, so the port's slots grew with play: LEVEL6 OLYM_7 standing
// still kept 318 dead objects more every 3000 ticks (1272 bytes each plus
// their strings), and the owner's CIA ran the 3DS's 32 MiB main heap dry in
// that room after ~6 minutes of play (docs/WORK_LEDGER.md 2026-11-28).
//
// THIS LIST holds one heap object per entry and its order (newest first, as
// before), so an entry can be erased from the middle without moving any other
// object. ScriptRuntime::reclaimRemoved decides which removed objects nothing
// points at any more and erases them here (`reclaim`).
//
// The interface is the deque's that the port used: index, front, back,
// push_front, push_back, clear and forward/reverse iteration yielding
// MdkObject&. Not copyable: it owns its objects.
// ============================================================================

#include <stddef.h>
#include <stdint.h>

#include <algorithm>
#include <deque>
#include <vector>

#include "scripts/object.h"

namespace mdk {
namespace scripts {

class ObjectList {
public:
    typedef std::deque<MdkObject*> Order;

    class iterator {
    public:
        iterator() {}
        explicit iterator(Order::iterator at) : at_(at) {}
        MdkObject& operator*() const { return **at_; }
        MdkObject* operator->() const { return *at_; }
        iterator& operator++() {
            ++at_;
            return *this;
        }
        bool operator==(const iterator& o) const { return at_ == o.at_; }
        bool operator!=(const iterator& o) const { return at_ != o.at_; }
        Order::iterator base() const { return at_; }

    private:
        Order::iterator at_;
    };

    class const_iterator {
    public:
        const_iterator() {}
        explicit const_iterator(Order::const_iterator at) : at_(at) {}
        // NOLINT: implicit, as the deque's iterator converts to its const_iterator.
        const_iterator(const iterator& it) : at_(it.base()) {}
        const MdkObject& operator*() const { return **at_; }
        const MdkObject* operator->() const { return *at_; }
        const_iterator& operator++() {
            ++at_;
            return *this;
        }
        bool operator==(const const_iterator& o) const { return at_ == o.at_; }
        bool operator!=(const const_iterator& o) const { return at_ != o.at_; }

    private:
        Order::const_iterator at_;
    };

    class reverse_iterator {
    public:
        reverse_iterator() {}
        explicit reverse_iterator(Order::reverse_iterator at) : at_(at) {}
        MdkObject& operator*() const { return **at_; }
        MdkObject* operator->() const { return *at_; }
        reverse_iterator& operator++() {
            ++at_;
            return *this;
        }
        bool operator==(const reverse_iterator& o) const { return at_ == o.at_; }
        bool operator!=(const reverse_iterator& o) const { return at_ != o.at_; }

    private:
        Order::reverse_iterator at_;
    };

    ObjectList() {}
    ~ObjectList() { clear(); }
    ObjectList(const ObjectList&) = delete;
    ObjectList& operator=(const ObjectList&) = delete;

    size_t size() const { return order_.size(); }
    bool empty() const { return order_.empty(); }
    MdkObject& operator[](size_t i) { return *order_[i]; }
    const MdkObject& operator[](size_t i) const { return *order_[i]; }
    MdkObject& front() { return *order_.front(); }
    const MdkObject& front() const { return *order_.front(); }
    MdkObject& back() { return *order_.back(); }
    const MdkObject& back() const { return *order_.back(); }

    // A copy of `obj`, at an address of its own, first (newest) or last.
    void push_front(const MdkObject& obj) { order_.push_front(new MdkObject(obj)); }
    void push_back(const MdkObject& obj) { order_.push_back(new MdkObject(obj)); }

    void clear() {
        for (size_t i = 0; i < order_.size(); i++) {
            delete order_[i];
        }
        order_.clear();
    }

    // Erases and frees every DEAD object whose address is not in `kept` (sorted
    // ascending). The others keep their order and
    // their addresses. Returns how many were freed; `freed` (may be null) gets
    // their addresses, for the caller's own lists -- never to be dereferenced.
    int32_t reclaim(const std::vector<const MdkObject*>& kept, std::vector<const MdkObject*>* freed) {
        int32_t count = 0;
        size_t to = 0;
        for (size_t i = 0; i < order_.size(); i++) {
            MdkObject* obj = order_[i];
            if (obj->dead && !std::binary_search(kept.begin(), kept.end(),
                                                 static_cast<const MdkObject*>(obj))) {
                if (freed != nullptr) {
                    freed->push_back(obj);
                }
                delete obj;
                count++;
                continue;
            }
            order_[to++] = obj;
        }
        order_.resize(to);
        return count;
    }

    iterator begin() { return iterator(order_.begin()); }
    iterator end() { return iterator(order_.end()); }
    const_iterator begin() const { return const_iterator(order_.begin()); }
    const_iterator end() const { return const_iterator(order_.end()); }
    reverse_iterator rbegin() { return reverse_iterator(order_.rbegin()); }
    reverse_iterator rend() { return reverse_iterator(order_.rend()); }

private:
    Order order_;
};

} // namespace scripts
} // namespace mdk
