// Imported by myt743_imported_place_error.mt.
class ImportedBase {
    public constructor() {}
    public function setZ(int z): int { return z; }
}

@Setter
class ImportedChild extends ImportedBase {
    public int z;
}
