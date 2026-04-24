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
public:
	// Leftist heap node
	struct Node {
		T value;
		Node *left;
		Node *right;
		int dist; // null-path length (rank)
		Node(const T &v) : value(v), left(nullptr), right(nullptr), dist(1) {}
	};

	Node *root = nullptr;
	size_t cnt = 0;
	Compare comp;

	// merge two heaps and return new root. Strong exception safety: if comp throws,
	// we do not modify the involved nodes because we recurse only after comparisons.
	static Node *merge_nodes(Node *a, Node *b, Compare &cmp) {
		if (!a) return b;
		if (!b) return a;
		// For max-heap semantics using Compare (default std::less), we want the
		// node with higher priority at top. If cmp(a->value, b->value) is true,
		// then b has higher priority.
		bool ab;
		try {
			ab = cmp(a->value, b->value);
		} catch (...) {
			throw runtime_error();
		}
		if (ab) std::swap(a, b);
		// Now a has the higher priority
		a->right = merge_nodes(a->right, b, cmp); // may throw runtime_error propagated
		int ld = a->left ? a->left->dist : 0;
		int rd = a->right ? a->right->dist : 0;
		if (ld < rd) std::swap(a->left, a->right);
		a->dist = (a->right ? a->right->dist : 0) + 1;
		return a;
	}

	// clone nodes (deep copy)
	static Node *clone(Node *x) {
		if (!x) return nullptr;
		Node *n = new Node(x->value);
		n->left = clone(x->left);
		n->right = clone(x->right);
		n->dist = x->dist;
		return n;
	}

	// delete nodes
	static void destroy(Node *x) {
		if (!x) return;
		destroy(x->left);
		destroy(x->right);
		delete x;
	}

	// count nodes in subtree
	static size_t count_nodes(Node *x) {
		if (!x) return 0;
		return 1 + count_nodes(x->left) + count_nodes(x->right);
	}
	/**
	 * @brief default constructor
	 */
	priority_queue() {}

	/**
	 * @brief copy constructor
	 * @param other the priority_queue to be copied
	 */
	priority_queue(const priority_queue &other) : root(clone(other.root)), cnt(other.cnt), comp(other.comp) {}

	/**
	 * @brief deconstructor
	 */
	~priority_queue() { destroy(root); }

	/**
	 * @brief Assignment operator
	 * @param other the priority_queue to be assigned from
	 * @return a reference to this priority_queue after assignment
	 */
	priority_queue &operator=(const priority_queue &other) {
		if (this == &other) return *this;
		Node *new_root = clone(other.root);
		destroy(root);
		root = new_root;
		cnt = other.cnt;
		comp = other.comp;
		return *this;
	}

	/**
	 * @brief get the top element of the priority queue.
	 * @return a reference of the top element.
	 * @throws container_is_empty if empty() returns true
	 */
	const T & top() const {
		if (!root) throw container_is_empty();
		return root->value;
	}

	/**
	 * @brief push new element to the priority queue.
	 * @param e the element to be pushed
	 */
	void push(const T &e) {
		Node *n = new Node(e);
		// Attempt merge; on comparator exception we must restore and throw runtime_error
		try {
			root = merge_nodes(root, n, comp);
			++cnt;
		} catch (runtime_error) {
			// merge failed due to comparator; do not change structure
			// root may have been unchanged because merge_nodes throws before linking
			delete n;
			throw runtime_error();
		}
	}

	/**
	 * @brief delete the top element from the priority queue.
	 * @throws container_is_empty if empty() returns true
	 */
	void pop() {
		if (!root) throw container_is_empty();
		Node *old = root;
		Node *l = root->left;
		Node *r = root->right;
		try {
			root = merge_nodes(l, r, comp);
			delete old;
			--cnt;
		} catch (runtime_error) {
			// restore
			root = old;
			root->left = l;
			root->right = r;
			throw runtime_error();
		}
	}

	/**
	 * @brief return the number of elements in the priority queue.
	 * @return the number of elements.
	 */
	size_t size() const { return cnt; }

	/**
	 * @brief check if the container is empty.
	 * @return true if it is empty, false otherwise.
	 */
	bool empty() const { return cnt == 0; }

	/**
	 * @brief merge another priority_queue into this one.
	 * The other priority_queue will be cleared after merging.
	 * The complexity is at most O(logn).
	 * @param other the priority_queue to be merged.
	 */
	void merge(priority_queue &other) {
		if (this == &other) return;
		// Perform merge with strong exception safety
		Node *a = root;
		Node *b = other.root;
		try {
			Node *nr = merge_nodes(a, b, comp);
			root = nr;
			cnt += other.cnt;
			other.root = nullptr;
			other.cnt = 0;
		} catch (runtime_error) {
			// restore unchanged
			throw runtime_error();
		}
	}
};

}

#endif
