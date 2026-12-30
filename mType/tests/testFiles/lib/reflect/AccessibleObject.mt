// AccessibleObject.mt - Base class for accessible members (Field, Method, Constructor)
// Part of the mType reflection API
//
// NAMES THE RUNTIME READS (MYT-569): pinned in mType/constants/StdlibContract.hpp
// (constants::stdlib::reflect). MYT-543: the engine builds this class's
// canonical instances natively and writes these fields by slot. Rename here
// and there together, or the stdlibContractNames test in CollectionsTestSuite
// fails.
//   class: AccessibleObject   fields: _accessible

class AccessibleObject {
    protected bool _accessible;

    public constructor() {
        this._accessible = false;
    }

    // Enable or disable access control bypass.
    // When set to true, allows access to private and protected members
    // (protected members always need it: reflection has no caller context).
    // MYT-553: it also allows Field.set on an instance final field; a static
    // final field is never writable.
    public function setAccessible(bool flag): void {
        this._accessible = flag;
    }

    // Check if access control bypass is enabled
    public function isAccessible(): bool {
        return this._accessible;
    }
}
