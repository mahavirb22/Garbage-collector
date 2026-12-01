#pragma once
#include <cstddef>
#include <vector>
#include <algorithm>
#include <utility>

namespace minigc {

struct GCHeader {
    bool marked = false;
    GCHeader* next = nullptr;
    std::size_t allocation_size = 0;
    virtual void trace() = 0;
    virtual ~GCHeader() = default;
};

inline GCHeader*& heap_head() {
    static GCHeader* h = nullptr;
    return h;
}

inline std::size_t& live_count() {
    static std::size_t c = 0;
    return c;
}

inline std::size_t& live_bytes() {
    static std::size_t bytes = 0;
    return bytes;
}

inline std::size_t& gc_threshold() {
    static std::size_t t = 4096;
    return t;
}

struct GCPtrBase {
    GCHeader* header = nullptr;
    std::size_t root_index = 0;
};

inline std::vector<GCPtrBase*>& roots() {
    static std::vector<GCPtrBase*> r;
    return r;
}

inline void register_root(GCPtrBase* p) {
    p->root_index = roots().size();
    roots().push_back(p);
}

inline void unregister_root(GCPtrBase* p) {
    auto& r = roots();
    const std::size_t index = p->root_index;
    if (index < r.size() && r[index] == p) {
        GCPtrBase* last = r.back();
        r[index] = last;
        last->root_index = index;
        r.pop_back();
    }
}

inline std::vector<GCHeader*>& mark_stack() {
    static std::vector<GCHeader*> stack;
    return stack;
}

inline void mark(GCHeader* h) {
    if (!h || h->marked) return;
    mark_stack().push_back(h);
    h->marked = true;
}

inline void sweep() {
    GCHeader** cur = &heap_head();
    while (*cur) {
        if (!(*cur)->marked) {
            GCHeader* garbage = *cur;
            *cur = garbage->next;
            --live_count();
            live_bytes() -= garbage->allocation_size;
            delete garbage;
        } else {
            (*cur)->marked = false;
            cur = &(*cur)->next;
        }
    }
}

inline void collect() {
    auto& stack = mark_stack();
    stack.clear();
    for (auto* r : roots())
        if (r->header) mark(r->header);
    while (!stack.empty()) {
        GCHeader* h = stack.back();
        stack.pop_back();
        h->trace();
    }
    sweep();
    const std::size_t bytes = live_bytes();
    gc_threshold() = bytes > static_cast<std::size_t>(-1) / 2
        ? static_cast<std::size_t>(-1)
        : std::max<std::size_t>(bytes * 2, 4096);
}

template <typename T>
struct Box : GCHeader {
    T value;
    template <typename... Args>
    Box(Args&&... args) : value(std::forward<Args>(args)...) {}
    void trace() override { value.gc_trace(); }
};

template <typename T> class gc_ptr;

template <typename T>
class member_ptr {
    GCHeader* header = nullptr;
public:
    member_ptr() = default;
    member_ptr(std::nullptr_t) {}
    member_ptr(const gc_ptr<T>& p);
    member_ptr& operator=(const gc_ptr<T>& p);
    member_ptr& operator=(std::nullptr_t) { header = nullptr; return *this; }
    T* operator->() const { return &static_cast<Box<T>*>(header)->value; }
    T& operator*() const { return static_cast<Box<T>*>(header)->value; }
    explicit operator bool() const { return header != nullptr; }
    void trace() const { mark(header); }
};

template <typename T>
class gc_ptr : public GCPtrBase {
public:
    gc_ptr() { register_root(this); }
    explicit gc_ptr(GCHeader* h) : GCPtrBase{h} { register_root(this); }
    gc_ptr(const gc_ptr& other) : GCPtrBase{other.header} { register_root(this); }
    gc_ptr& operator=(const gc_ptr& other) { header = other.header; return *this; }
    gc_ptr& operator=(std::nullptr_t) { header = nullptr; return *this; }
    ~gc_ptr() { unregister_root(this); }

    T* operator->() const { return &static_cast<Box<T>*>(header)->value; }
    T& operator*() const { return static_cast<Box<T>*>(header)->value; }
    explicit operator bool() const { return header != nullptr; }
    GCHeader* raw_header() const { return header; }
};

template <typename T>
member_ptr<T>::member_ptr(const gc_ptr<T>& p) : header(p.raw_header()) {}

template <typename T>
member_ptr<T>& member_ptr<T>::operator=(const gc_ptr<T>& p) {
    header = p.raw_header();
    return *this;
}

template <typename T, typename... Args>
gc_ptr<T> gc_new(Args&&... args) {
    const std::size_t allocation_size = sizeof(Box<T>);
    const std::size_t bytes = live_bytes();
    if (bytes >= gc_threshold() ||
        allocation_size > gc_threshold() - bytes)
        collect();

    auto* box = new Box<T>(std::forward<Args>(args)...);
    box->allocation_size = allocation_size;
    box->next = heap_head();
    heap_head() = box;
    ++live_count();
    live_bytes() += allocation_size;
    return gc_ptr<T>(box);
}

}
