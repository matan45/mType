// Bootstrap for the MYT-559 catalog tests in PluginTestSuite: the import
// alias registers Int a second time, under MyInt. Loaded with
// parseAndRegisterClasses, so no top-level code runs.
import {Int as MyInt} from "../lib/primitives/Int.mt";

class CatalogProbeBox {
    public int x;

    public constructor() {
        this.x = 1;
    }
}
