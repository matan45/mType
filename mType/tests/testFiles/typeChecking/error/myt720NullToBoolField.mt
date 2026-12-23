// MYT-720: null does not go into a primitive, `string` included.
class Holder {
    public bool on = true;
    public function clear(): void { this.on = null; }
}

new Holder().clear();
