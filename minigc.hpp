#pragma once
#include <cstddef>
#include <vector>
#include <algorithm>
#include <utility>

namespace minigc {

struct GCHeader {
    bool marked = false;
    GCHeader* next = nullptr;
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

inline std::size_t& gc_threshold() {
    static std::size_t t = 64;
    return t;
}

struct GCPtrBase {
    GCHeader* header = nullptr;
};

inline std::vector<GCPtrBase*>& roots() {
    static std::vector<GCPtrBase*> r;
    return r;
}

inline void register_root(GCPtrBase* p) {
    roots().push_back(p);
}

inline void unregister_root(GCPtrBase* p) {
    auto& r = roots();
    auto it = std::find(r.begin(), r.end(), p);
    if (it != r.end()) {
        *it = r.back();
        r.pop_back();
    }
}

inline void mark(GCHeader* h) {
    if (!h || h->marked) return;
    h->marked = true;
    h->trace();
}

inline void sweep() {
    GCHeader** cur = &heap_head();
    while (*cur) {
        if (!(*cur)->marked) {
            GCHeader* garbage = *cur;
            *cur = garbage->next;
            --live_count();
            delete garbage;
        } else {
            (*cur)->marked = false;
            cur = &(*cur)->next;
        }
    }
}

inline void collect() {
    for (auto* r : roots())
        if (r->header) mark(r->header);
    sweep();
    gc_threshold() = std::max<std::size_t>(live_count() * 2, 64);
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
    if (live_count() >= gc_threshold()) collect();
    auto* box = new Box<T>(std::forward<Args>(args)...);
    box->next = heap_head();
    heap_head() = box;
    ++live_count();
    return gc_ptr<T>(box);
}

}
