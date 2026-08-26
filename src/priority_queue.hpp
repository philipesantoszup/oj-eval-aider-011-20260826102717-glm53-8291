#ifndef SJTU_PRIORITY_QUEUE_HPP
#define SJTU_PRIORITY_QUEUE_HPP

#include <cstddef>
#include <functional>
#include "exceptions.hpp"

namespace sjtu {
/**
 * @brief a container like std::priority_queue which is a heap internal.
 * **Exception Safety**: The `Compare` operation might throw exceptions for certain data.
 * In such cases, any ongoing operation should be terminated, and the priority queue should be restored to its original state before the operation began.
 */
template<typename T, class Compare = std::less<T>>
class priority_queue {
private:
	struct Node {
		T value;
		Node *left;
		Node *right;
		int dist; // null path length (npl); npl(nullptr) == 0, leaf == 1

		Node(const T &v) : value(v), left(nullptr), right(nullptr), dist(1) {}
	};

	Node *root;
	size_t count_;
	Compare cmp;

	static int npl(Node *n) {
		return n == nullptr ? 0 : n->dist;
	}

	/**
	 * Meld two leftist heaps rooted at a and b; returns the new root.
	 *
	 * Exception safety: every Compare invocation happens on the way DOWN the
	 * recursion, while every structural mutation happens on the way UP.
	 * Therefore, if Compare throws, no mutation has happened yet and both
	 * heaps are left completely untouched.
	 */
	Node *meld(Node *a, Node *b) {
		if (a == nullptr) return b;
		if (b == nullptr) return a;
		if (cmp(b->value, a->value)) {
			Node *t = a;
			a = b;
			b = t;
		}
		Node *merged = meld(a->right, b);
		a->right = merged;
		if (npl(a->left) < npl(a->right)) {
			Node *t = a->left;
			a->left = a->right;
			a->right = t;
		}
		a->dist = npl(a->right) + 1;
		return a;
	}

	/** Deep-copy a heap. Cleans up partially built nodes if T's copy throws. */
	Node *clone(Node *n) {
		if (n == nullptr) return nullptr;
		Node *c = new Node(n->value);
		c->dist = n->dist;
		try {
			c->left = clone(n->left);
		} catch (...) {
			delete c;
			throw;
		}
		try {
			c->right = clone(n->right);
		} catch (...) {
			destroy(c->left);
			delete c;
			throw;
		}
		return c;
	}

	/** Iteratively destroy a heap (flattens to a right vine) to avoid deep recursion. */
	static void destroy(Node *n) {
		while (n != nullptr) {
			if (n->left != nullptr) {
				Node *r = n->left;
				while (r->right != nullptr) r = r->right;
				r->right = n->right;
				n->right = n->left;
				n->left = nullptr;
			} else {
				Node *next = n->right;
				delete n;
				n = next;
			}
		}
	}

public:
	/**
	 * @brief default constructor
	 */
	priority_queue() : root(nullptr), count_(0), cmp() {}

	/**
	 * @brief copy constructor
	 * @param other the priority_queue to be copied
	 */
	priority_queue(const priority_queue &other) : root(nullptr), count_(0), cmp() {
		root = clone(other.root);
		count_ = other.count_;
	}

	/**
	 * @brief deconstructor
	 */
	~priority_queue() {
		destroy(root);
		root = nullptr;
		count_ = 0;
	}

	/**
	 * @brief Assignment operator
	 * @param other the priority_queue to be assigned from
	 * @return a reference to this priority_queue after assignment
	 */
	priority_queue &operator=(const priority_queue &other) {
		if (this == &other) return *this;
		Node *newRoot = clone(other.root); // may throw; *this untouched then
		destroy(root);
		root = newRoot;
		count_ = other.count_;
		return *this;
	}

	/**
	 * @brief get the top element of the priority queue.
	 * @return a reference of the top element.
	 * @throws container_is_empty if empty() returns true
	 */
	const T & top() const {
		if (empty()) throw container_is_empty();
		return root->value;
	}

	/**
	 * @brief push new element to the priority queue.
	 * @param e the element to be pushed
	 */
	void push(const T &e) {
		Node *n = new Node(e); // if T's copy ctor throws, heap untouched
		try {
			root = meld(root, n);
		} catch (...) {
			// Compare threw: heap is untouched; drop the temporary node.
			delete n;
			throw runtime_error();
		}
		++count_;
	}

	/**
	 * @brief delete the top element from the priority queue.
	 * @throws container_is_empty if empty() returns true
	 */
	void pop() {
		if (empty()) throw container_is_empty();
		Node *old = root;
		try {
			root = meld(root->left, root->right);
		} catch (...) {
			// Compare threw: root (and its subtrees) are untouched.
			throw runtime_error();
		}
		delete old;
		--count_;
	}

	/**
	 * @brief return the number of elements in the priority queue.
	 * @return the number of elements.
	 */
	size_t size() const {
		return count_;
	}

	/**
	 * @brief check if the container is empty.
	 * @return true if it is empty, false otherwise
	 */
	bool empty() const {
		return count_ == 0;
	}

	/**
	 * @brief merge another priority_queue into this one.
	 * The other priority_queue will be cleared after merging.
	 * The complexity is at most O(logn).
	 * @param other the priority_queue to be merged.
	 */
	void merge(priority_queue &other) {
		if (this == &other) return;
		Node *merged;
		try {
			merged = meld(root, other.root);
		} catch (...) {
			// Compare threw: both heaps are untouched.
			throw runtime_error();
		}
		root = merged;
		count_ += other.count_;
		other.root = nullptr;
		other.count_ = 0;
	}
};

}

#endif
