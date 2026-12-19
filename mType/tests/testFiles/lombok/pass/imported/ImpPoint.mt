// MYT-652 helper: an unannotated int-only class. Structural equals/hashCode
// (MYT-274) are synthesized for it, whatever file declares it.
class ImpPoint {
    private int x;
    private int y;

    public constructor(int x, int y) {
        this.x = x;
        this.y = y;
    }
}
