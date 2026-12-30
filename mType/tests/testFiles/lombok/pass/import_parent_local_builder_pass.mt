// MYT-652: a local @Builder class extends a class from an imported file. The
// builder mirrors the inherited field and the parent's @AllArgsConstructor and
// @Getter exist, as in builder_inheritance_pass (one file).
import * from "imported/ImpBase.mt";

@Builder
@Getter
class Derived extends ImpBase {
    private string label;
}

Derived d = Derived::builder().id(7).label("widget").build();
print(d.getId());
print(d.getLabel());
