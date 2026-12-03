#ifndef ACTION_STACK_HPP
#define ACTION_STACK_HPP

#include "Expense.hpp"
#include <cstddef>
#include <utility>

enum class ActionType {
    ADD,
    DELETE
};

struct Action {
    ActionType type;
    Expense expense;
    size_t index; // position where the expense was added or removed
};

// Custom stack implemented on a singly-linked list (no STL containers)
class ActionStack {
private:
    struct Node {
        Action action;
        Node* next;
        Node(const Action& act, Node* nxt) : action(act), next(nxt) {}
    };

    Node* topNode_;
    size_t count_;

public:
    ActionStack() : topNode_(nullptr), count_(0) {}

    ~ActionStack() {
        clear();
    }

    // Copy constructor
    ActionStack(const ActionStack& other) : topNode_(nullptr), count_(0) {
        if (!other.topNode_) return;
        // Replicate stack preserving order
        Node* curr = other.topNode_;
        Node** dest = &topNode_;
        while (curr) {
            *dest = new Node(curr->action, nullptr);
            dest = &((*dest)->next);
            curr = curr->next;
            ++count_;
        }
    }

    // Copy assignment
    ActionStack& operator=(const ActionStack& other) {
        if (this != &other) {
            clear();
            Node* curr = other.topNode_;
            Node** dest = &topNode_;
            while (curr) {
                *dest = new Node(curr->action, nullptr);
                dest = &((*dest)->next);
                curr = curr->next;
                ++count_;
            }
        }
        return *this;
    }

    // Move constructor
    ActionStack(ActionStack&& other) noexcept : topNode_(other.topNode_), count_(other.count_) {
        other.topNode_ = nullptr;
        other.count_ = 0;
    }

    // Move assignment
    ActionStack& operator=(ActionStack&& other) noexcept {
        if (this != &other) {
            clear();
            topNode_ = other.topNode_;
            count_ = other.count_;
            other.topNode_ = nullptr;
            other.count_ = 0;
        }
        return *this;
    }

    void push(const Action& act) {
        topNode_ = new Node(act, topNode_);
        ++count_;
    }

    bool pop(Action& outAct) {
        if (!topNode_) {
            return false;
        }
        Node* temp = topNode_;
        outAct = temp->action;
        topNode_ = topNode_->next;
        delete temp;
        --count_;
        return true;
    }

    bool empty() const noexcept {
        return topNode_ == nullptr;
    }

    size_t size() const noexcept {
        return count_;
    }

    void clear() noexcept {
        while (topNode_) {
            Node* temp = topNode_;
            topNode_ = topNode_->next;
            delete temp;
        }
        count_ = 0;
    }
};

#endif // ACTION_STACK_HPP
