#pragma once
#include <vector>
#include <memory>
#include <optional>
#include <algorithm>
// Controllers depend on this interface only (Dependency Inversion).
template <class T> int idOf(const T& t) { return t.getId(); }
template <class T> int idOf(const std::shared_ptr<T>& p) { return p->getId(); }

template <class T>
class IRepository {
public:
    virtual ~IRepository() = default;
    virtual void add(const T& item) = 0;
    virtual std::optional<T> findById(int id) const = 0;
    virtual std::vector<T> getAll() const = 0;
    virtual bool update(const T& item) = 0;
    virtual bool remove(int id) = 0;
    virtual int nextId() const = 0;
    virtual void clear() = 0;
};

template <class T>
class InMemoryRepository : public IRepository<T> {
    std::vector<T> items;
public:
    void add(const T& item) override { items.push_back(item); }
    std::optional<T> findById(int id) const override {
        for (auto& i : items) if (idOf(i) == id) return i;
        return std::nullopt;
    }
    std::vector<T> getAll() const override { return items; }
    bool update(const T& item) override {
        for (auto& i : items) if (idOf(i) == idOf(item)) { i = item; return true; }
        return false;
    }
    bool remove(int id) override {
        auto it = std::remove_if(items.begin(), items.end(), [&](const T& i) { return idOf(i) == id; });
        bool found = it != items.end(); items.erase(it, items.end()); return found;
    }
    int nextId() const override { int m = 0; for (auto& i : items) m = std::max(m, idOf(i)); return m + 1; }
    void clear() override { items.clear(); }
};
