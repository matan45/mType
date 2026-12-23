// Bootstrap for the MYT-559 catalog tests in PluginTestSuite: Int is imported
// under an alias, which is a name of this file only. Loaded with
// parseAndRegisterClasses, so no top-level code runs.
import {Int as MyInt} from "../lib/primitives/Int.mt";

class CatalogProbeBox {
    public int x;

    public constructor() {
        this.x = 1;
    }
}
