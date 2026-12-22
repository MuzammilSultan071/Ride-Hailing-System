#pragma once
#include <algorithm>
#include <memory>
#include <mutex>
#include <shared_mutex>
#include <stdexcept>
#include <vector>

namespace ride {
// Unique positive integer keys. Internal separator i = minimum of child i+1.
// Fixed root address. No node is reclaimed until the index is destroyed.
template <class T, size_t Max = 31> class BPlus {
    static_assert(Max >= 3 && Max % 2 == 1);
    using Ptr = std::shared_ptr<T>;
    struct Node {
        mutable std::shared_mutex latch;
        std::vector<int> keys;
        std::vector<Ptr> values;
        std::vector<std::unique_ptr<Node>> children;
        Node *next = nullptr;
        Node() {
            keys.reserve(Max);
            values.reserve(Max);
            children.reserve(Max + 1);
        }
        bool leaf() const { return children.empty(); }
        size_t route(int k) const {
            return std::upper_bound(keys.begin(), keys.end(), k) - keys.begin();
        }
        size_t lower(int k) const {
            return std::lower_bound(keys.begin(), keys.end(), k) - keys.begin();
        }
    } root;

    // Both parent and full child are exclusively held or still private.
    static void split(Node &parent, size_t i, std::unique_ptr<Node> right) {
        auto &left = *parent.children[i];
        constexpr size_t mid = Max / 2;
        int separator = left.keys[mid];
        size_t cut = mid;
        if (left.leaf()) {
            right->values.assign(left.values.begin() + mid, left.values.end());
            left.values.resize(mid);
            right->next = left.next;
            left.next = right.get();
        } else {
            ++cut; // Promote the internal key, copy the leaf key.
            for (size_t j = cut; j < left.children.size(); ++j)
                right->children.push_back(std::move(left.children[j]));
            left.children.resize(cut);
        }
        right->keys.assign(left.keys.begin() + cut, left.keys.end());
        left.keys.resize(mid);
        parent.keys.insert(parent.keys.begin() + i, separator);
        parent.children.insert(parent.children.begin() + i + 1, std::move(right));
    }
    static void grow(Node &n) {
        auto left = std::make_unique<Node>();
        auto right = std::make_unique<Node>();
        left->keys.swap(n.keys);
        left->values.swap(n.values);
        left->children.swap(n.children);
        n.children.push_back(std::move(left));
        split(n, 0, std::move(right));
    }
    struct Bounds {
        int first, last, depth;
    };
    static Bounds check(const Node &n, const Node *&prev, bool top) {
        auto require = [](bool ok) {
            if (!ok)
                throw std::logic_error("B+ invariant");
        };
        auto s = n.keys.size();
        require(s <= Max && (top || s >= Max / 2));
        require(std::adjacent_find(n.keys.begin(), n.keys.end(), std::greater_equal<int>()) ==
                n.keys.end());
        if (n.leaf()) {
            require(n.values.size() == s && (!prev || prev->next == &n));
            prev = &n;
            if (!s)
                return {0, 0, 0};
            return {n.keys.front(), n.keys.back(), 0};
        }
        require(s && n.children.size() == s + 1 && n.values.empty());
        auto b = check(*n.children.front(), prev, false);
        for (size_t i = 1; i <= s; ++i) {
            auto c = check(*n.children[i], prev, false);
            require(b.last < c.first && c.first == n.keys[i - 1] && b.depth == c.depth);
            b.last = c.last;
        }
        ++b.depth;
        return b;
    }

  public:
    Ptr get(int key) const {
        auto n = &root;
        std::shared_lock hold(n->latch);
        while (!n->leaf()) {
            n = n->children[n->route(key)].get();
            std::shared_lock child(n->latch);
            hold = std::move(child);
        }
        auto i = n->lower(key);
        return i < n->keys.size() && n->keys[i] == key ? n->values[i] : nullptr;
    }
    bool insert(int key, Ptr value) {
        if (key <= 0 || !value)
            return false;
        auto n = &root;
        std::unique_lock hold(n->latch);
        if (n->keys.size() == Max)
            grow(*n);
        while (!n->leaf()) {
            auto i = n->route(key);
            auto child = n->children[i].get();
            std::unique_lock below(child->latch);
            if (child->keys.size() == Max) {
                split(*n, i, std::make_unique<Node>());
                if (key >= n->keys[i]) {
                    child = n->children[i + 1].get();
                    below = std::unique_lock(child->latch);
                }
            }
            n = child;
            hold = std::move(below); // A non-full child cannot split back into us.
        }
        auto i = n->lower(key);
        if (i < n->keys.size() && n->keys[i] == key)
            return false;
        n->keys.insert(n->keys.begin() + i, key);
        n->values.insert(n->values.begin() + i, std::move(value));
        return true;
    }
    // Caller freezes writers for a consistent multi-leaf snapshot.
    template <class F> void scan(int lo, int hi, F visit) const {
        auto n = &root;
        while (!n->leaf())
            n = n->children[n->route(lo)].get();
        for (size_t i = n->lower(lo); n; n = n->next, i = 0) {
            for (; i < n->keys.size(); ++i) {
                if (n->keys[i] > hi)
                    return;
                visit(n->values[i]);
            }
        }
    }
    void validate() const {
        const Node *prev = nullptr;
        check(root, prev, true);
        if (prev->next)
            throw std::logic_error("B+ tail");
    }
};
} // namespace ride
