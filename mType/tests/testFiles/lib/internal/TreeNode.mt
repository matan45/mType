// TreeNode<K, V> - internal node of the AVL tree behind TreeMap and TreeSet
// (MYT-587). A private implementation detail, like internal/Node.mt for
// LinkedList; scripts never see one.
//
// `height` is the number of nodes on the longest path down to a leaf (a leaf
// has height 1, an empty subtree 0).

class TreeNode<K, V> {
    public K key;
    public V value;
    public TreeNode<K, V>? left;
    public TreeNode<K, V>? right;
    public int height;

    constructor(K key, V value) {
        this.key = key;
        this.value = value;
        this.left = null;
        this.right = null;
        this.height = 1;
    }
}
