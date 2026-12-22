// Speicher fuer std-Container ins PSRAM legen (internen RAM sparen) – ohne PSRAM (Satelliten, CYD) normaler Heap.
//
// PsramAllocator<T>  Allocator fuer std-Container: PSRAM, wenn vorhanden, sonst interner RAM.
//                    Nur der Container selbst liegt dort; Elemente wie std::string holen ihren Text weiter normal.
// PsDeque<T>         std::deque mit diesem Allocator (z. B. als lokale Variable zum Tauschen).
// LazyPsDeque<T>     fuer statische/globale Warteschlangen: wird erst beim ersten Eintrag angelegt.
//                    Grund: eine std::deque holt schon im Konstruktor ~550 Byte, und die globalen Konstruktoren
//                    laufen, BEVOR das PSRAM am Heap haengt (initArduino) – der Block laege sonst immer intern,
//                    auch wenn das Modul aus ist.
// Sperren wie bisher beim Aufrufer: der Inhalt ist nicht threadsicher, nur das Anlegen selbst.
#pragma once
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <deque>
#include <new>
#include <utility>
#include "esp_heap_caps.h"

template <class T> struct PsramAllocator {
  typedef T value_type;
  PsramAllocator() noexcept = default;
  template <class U> PsramAllocator(const PsramAllocator<U> &) noexcept {}
  T *allocate(size_t n) {
    void *p = nullptr;
    // erst PSRAM, sonst irgendein Heap (ein Aufruf: ohne PSRAM kein Fehlalarm im Speicher-Fehlerhaken)
    if (n <= SIZE_MAX / sizeof(T))
      p = heap_caps_malloc_prefer(n * sizeof(T), 2, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT, MALLOC_CAP_DEFAULT);
    if (!p) std::__throw_bad_alloc();   // wie operator new
    return static_cast<T *>(p);
  }
  void deallocate(T *p, size_t) noexcept { heap_caps_free(p); }
};
template <class A, class B> bool operator==(const PsramAllocator<A> &, const PsramAllocator<B> &) noexcept {
  return true;
}
template <class A, class B> bool operator!=(const PsramAllocator<A> &, const PsramAllocator<B> &) noexcept {
  return false;
}

template <class T> using PsDeque = std::deque<T, PsramAllocator<T>>;

template <class T> class LazyPsDeque {
 public:
  typedef PsDeque<T> Q;
  typedef typename Q::iterator iterator;
  constexpr LazyPsDeque() noexcept {}
  LazyPsDeque(const LazyPsDeque &) = delete;
  LazyPsDeque &operator=(const LazyPsDeque &) = delete;

  // Anlegen beim ersten Zugriff; treffen sich zwei Tasks, gewinnt einer und der andere gibt seine wieder frei
  Q &get() {
    Q *q = p_.load(std::memory_order_acquire);
    if (!q) {
      Q *n = new Q();
      if (p_.compare_exchange_strong(q, n, std::memory_order_acq_rel)) q = n;
      else delete n;
    }
    return *q;
  }

  // Abfragen und Leeren legen nichts an
  bool empty() const {
    Q *q = p_.load(std::memory_order_acquire);
    return !q || q->empty();
  }
  size_t size() const {
    Q *q = p_.load(std::memory_order_acquire);
    return q ? q->size() : 0;
  }
  void clear() {
    Q *q = p_.load(std::memory_order_acquire);
    if (q) q->clear();
  }
  // Inhalt tauschen (o = lokale PsDeque); beide leer: nichts zu tun
  void swap(Q &o) {
    if (o.empty() && empty()) return;
    get().swap(o);
  }

  void push_back(const T &v) { get().push_back(v); }
  void push_back(T &&v) { get().push_back(std::move(v)); }
  T &front() { return get().front(); }
  T &back() { return get().back(); }
  void pop_front() { get().pop_front(); }
  void pop_back() { get().pop_back(); }
  iterator begin() { return get().begin(); }
  iterator end() { return get().end(); }
  iterator erase(iterator it) { return get().erase(it); }

 private:
  std::atomic<Q *> p_{nullptr};
};
