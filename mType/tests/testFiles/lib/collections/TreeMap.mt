// TreeMap<K,V> - a sorted map: an AVL tree ordered by a comparator (MYT-587).
//
// Balance: an AVL tree. Every node's two subtrees differ in height by at most
// one, so the height stays below 1.45 * log2(size + 2): put, get,
// containsKey, remove and the navigation methods (firstKey, lastKey,
// floorKey, ceilingKey, lowerKey, higherKey) are O(log n). Inserting 10000
// ascending keys builds a tree of height 14 (collections/pass/
// treeMapAscendingInsertBalanced.mt).
//
// Recursion: put and remove recurse once per level, so their depth is the
// tree height (logarithmic, far below the VM call-depth limit). Iteration
// never recurses: getKeys/getValues walk the tree in order with an explicit
// stack.
//
// Order: iteration, getKeys/getValues/toArray, keys/values/entries (from
// AbstractMap), stream and toString all run in key order. Keys that the
// comparator calls equal are the same key (as Java's TreeMap).
//
// Construction: new TreeMap<K, V>(comparator), or TreeMap::natural<A, B>()
// for keys that implement Comparable.
//
// FAIL-LOUD CONTRACT (as MYT-571): a null key or comparator throws
// IllegalArgumentException; firstKey/lastKey on an empty map throw
// NoSuchElementException. Values may be null.
//
// JSON: not serialisable. Its comparator is a function value, so
// Json.serialize throws UnsupportedOperationException naming the field.
//
// BASE (MYT-573): AbstractMap provides equals (any Map with the same mappings:
// a TreeMap equals a HashMap with the same content), hashCode, toString,
// putAll, containsValue and the MYT-575 operations.
//
// Left out on purpose: live range views (headMap, tailMap, subMap).
import * from "../../lib/interfaces/SortedMap.mt";
import * from "../../lib/interfaces/Map.mt";
import * from "../../lib/interfaces/Comparable.mt";
import * from "../../lib/collections/AbstractMap.mt";
import * from "../../lib/internal/TreeNode.mt";
import * from "../../lib/Iterator.mt";
import * from "../../lib/iterators/ArrayIteratorHelper.mt";
import * from "../../lib/functional/Comparator.mt";
import * from "../../lib/functional/Comparators.mt";
import * from "../../lib/stream/Stream.mt";
import * from "../../lib/stream/StreamImpl.mt";
import * from "../../lib/exceptions/IllegalArgumentException.mt";
import * from "../../lib/exceptions/NoSuchElementException.mt";
import * from "../../lib/exceptions/UnsupportedOperationException.mt";

class TreeMap<K,V> extends AbstractMap<K,V> implements SortedMap<K,V> {
    TreeNode<K, V>? root;
    int count;
    Comparator<K> comparator;
    // put's previous value, carried out of the recursive insert.
    V? replaced;
    // Whether the last recursive remove found its key.
    bool removedFlag;

    public constructor(Comparator<K> comparator) {
        if (comparator == null) {
            throw new IllegalArgumentException("TreeMap: comparator cannot be null");
        }
        this.comparator = comparator;
        this.root = null;
        this.count = 0;
        this.replaced = null;
        this.removedFlag = false;
    }

    // A map in natural key order (A implements Comparable<A>).
    public static function <A extends Comparable<A>, B> natural(): TreeMap<A, B> {
        return new TreeMap<A, B>(Comparators::naturalOrder<A>());
    }

    // ===== Map =====

    @Override
    public function put(K key, V value): V {
        if (key == null) {
            throw new IllegalArgumentException("TreeMap.put: key cannot be null");
        }
        this.replaced = null;
        this.root = this.insertAt(this.root, key, value);
        return this.replaced;
    }

    @Override
    public function get(K key): V {
        TreeNode<K, V>? node = this.find(key, "TreeMap.get");
        if (node == null) {
            return null;
        }
        return node.value;
    }

    @Override
    public function containsKey(K key): bool {
        return this.find(key, "TreeMap.containsKey") != null;
    }

    @Override
    public function remove(K key): bool {
        if (key == null) {
            throw new IllegalArgumentException("TreeMap.remove: key cannot be null");
        }
        this.removedFlag = false;
        this.root = this.removeAt(this.root, key);
        return this.removedFlag;
    }

    @Override
    public function size(): int {
        return this.count;
    }

    @Override
    public function clear(): void {
        this.root = null;
        this.count = 0;
    }

    // Keys in ascending order.
    @Override
    public function getKeys(): K[] {
        K[] keys = new K[this.count];
        V[] values = new V[this.count];
        this.walk(keys, values);
        return keys;
    }

    // Values in the order of their keys.
    @Override
    public function getValues(): V[] {
        K[] keys = new K[this.count];
        V[] values = new V[this.count];
        this.walk(keys, values);
        return values;
    }

    @Override
    public function toArray(): K[] {
        return this.getKeys();
    }

    // Over a snapshot of the keys, in ascending order.
    @Override
    public function iterator(): Iterator<K> {
        return new ArrayIteratorHelper<K>(this.getKeys());
    }

    public function stream(): Stream<K> {
        return new StreamImpl<K>(this.iterator());
    }

    // ===== SortedMap =====

    public function firstKey(): K {
        TreeNode<K, V>? start = this.root;
        if (start == null) {
            throw new NoSuchElementException("TreeMap.firstKey: map is empty");
        }
        TreeNode<K, V> node = start;
        TreeNode<K, V>? next = node.left;
        while (next != null) {
            node = next;
            next = node.left;
        }
        return node.key;
    }

    public function lastKey(): K {
        TreeNode<K, V>? start = this.root;
        if (start == null) {
            throw new NoSuchElementException("TreeMap.lastKey: map is empty");
        }
        TreeNode<K, V> node = start;
        TreeNode<K, V>? next = node.right;
        while (next != null) {
            node = next;
            next = node.right;
        }
        return node.key;
    }

    public function floorKey(K key): K? {
        return this.nearest(key, true, true, "TreeMap.floorKey");
    }

    public function ceilingKey(K key): K? {
        return this.nearest(key, false, true, "TreeMap.ceilingKey");
    }

    public function lowerKey(K key): K? {
        return this.nearest(key, true, false, "TreeMap.lowerKey");
    }

    public function higherKey(K key): K? {
        return this.nearest(key, false, false, "TreeMap.higherKey");
    }

    // The tree's height (0 when empty). For tests and diagnostics: the AVL
    // bound keeps it below 1.45 * log2(size + 2).
    public function height(): int {
        return this.heightOf(this.root);
    }

    // ===== Tree internals =====

    private function find(K key, string operation): TreeNode<K, V>? {
        if (key == null) {
            throw new IllegalArgumentException(operation + ": key cannot be null");
        }
        TreeNode<K, V>? node = this.root;
        while (node != null) {
            TreeNode<K, V> here = node;
            int c = this.comparator.compare(key, here.key);
            if (c == 0) {
                return here;
            }
            if (c < 0) {
                node = here.left;
            } else {
                node = here.right;
            }
        }
        return null;
    }

    // The nearest key below (below == true) or above `key`, including an
    // equal key when `inclusive`.
    private function nearest(K key, bool below, bool inclusive, string operation): K? {
        if (key == null) {
            throw new IllegalArgumentException(operation + ": key cannot be null");
        }
        K? best = null;
        TreeNode<K, V>? node = this.root;
        while (node != null) {
            TreeNode<K, V> here = node;
            int c = this.comparator.compare(key, here.key);
            if (c == 0 && inclusive) {
                return here.key;
            }
            if (below) {
                if (c > 0) {
                    best = here.key;
                    node = here.right;
                } else {
                    node = here.left;
                }
            } else {
                if (c < 0) {
                    best = here.key;
                    node = here.left;
                } else {
                    node = here.right;
                }
            }
        }
        return best;
    }

    private function insertAt(TreeNode<K, V>? node, K key, V value): TreeNode<K, V> {
        if (node == null) {
            this.count = this.count + 1;
            return new TreeNode<K, V>(key, value);
        }
        int c = this.comparator.compare(key, node.key);
        if (c == 0) {
            this.replaced = node.value;
            node.value = value;
            return node;
        }
        if (c < 0) {
            node.left = this.insertAt(node.left, key, value);
        } else {
            node.right = this.insertAt(node.right, key, value);
        }
        return this.rebalance(node);
    }

    private function removeAt(TreeNode<K, V>? node, K key): TreeNode<K, V>? {
        if (node == null) {
            return null;
        }
        int c = this.comparator.compare(key, node.key);
        if (c < 0) {
            node.left = this.removeAt(node.left, key);
        } else if (c > 0) {
            node.right = this.removeAt(node.right, key);
        } else {
            this.removedFlag = true;
            this.count = this.count - 1;
            TreeNode<K, V>? right = node.right;
            if (node.left == null) {
                return right;
            }
            if (right == null) {
                return node.left;
            }
            // Two children: take the successor's entry, then remove the
            // successor (the smallest node of the right subtree).
            TreeNode<K, V> successor = right;
            while (successor.left != null) {
                successor = successor.left;
            }
            node.key = successor.key;
            node.value = successor.value;
            node.right = this.removeMin(right);
        }
        return this.rebalance(node);
    }

    private function removeMin(TreeNode<K, V> node): TreeNode<K, V>? {
        TreeNode<K, V>? left = node.left;
        if (left == null) {
            return node.right;
        }
        node.left = this.removeMin(left);
        return this.rebalance(node);
    }

    private function heightOf(TreeNode<K, V>? node): int {
        if (node == null) {
            return 0;
        }
        return node.height;
    }

    private function updateHeight(TreeNode<K, V> node): void {
        int l = this.heightOf(node.left);
        int r = this.heightOf(node.right);
        if (l > r) {
            node.height = l + 1;
        } else {
            node.height = r + 1;
        }
    }

    // Restores the AVL balance at `node` after one insert or remove below it.
    private function rebalance(TreeNode<K, V> node): TreeNode<K, V> {
        this.updateHeight(node);
        int balance = this.heightOf(node.left) - this.heightOf(node.right);
        TreeNode<K, V>? left = node.left;
        TreeNode<K, V>? right = node.right;
        if (balance > 1 && left != null) {
            if (this.heightOf(left.left) < this.heightOf(left.right)) {
                node.left = this.rotateLeft(left);
            }
            return this.rotateRight(node);
        }
        if (balance < -1 && right != null) {
            if (this.heightOf(right.right) < this.heightOf(right.left)) {
                node.right = this.rotateRight(right);
            }
            return this.rotateLeft(node);
        }
        return node;
    }

    private function rotateRight(TreeNode<K, V> node): TreeNode<K, V> {
        TreeNode<K, V>? pivot = node.left;
        if (pivot == null) {
            return node;
        }
        node.left = pivot.right;
        pivot.right = node;
        this.updateHeight(node);
        this.updateHeight(pivot);
        return pivot;
    }

    private function rotateLeft(TreeNode<K, V> node): TreeNode<K, V> {
        TreeNode<K, V>? pivot = node.right;
        if (pivot == null) {
            return node;
        }
        node.right = pivot.left;
        pivot.left = node;
        this.updateHeight(node);
        this.updateHeight(pivot);
        return pivot;
    }

    // In-order walk with an explicit stack (no recursion), filling `keys` and
    // `values` in ascending key order. The AVL height bound keeps the stack
    // under 64 entries for any size that fits in memory.
    private function walk(K[] keys, V[] values): void {
        TreeNode<K, V>[] stack = new TreeNode<K, V>[64];
        int top = 0;
        int n = 0;
        TreeNode<K, V>? current = this.root;
        while (current != null || top > 0) {
            while (current != null) {
                stack[top] = current;
                top = top + 1;
                current = current.left;
            }
            top = top - 1;
            TreeNode<K, V> node = stack[top];
            keys[n] = node.key;
            values[n] = node.value;
            n = n + 1;
            current = node.right;
        }
    }
}
