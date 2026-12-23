// MYT-728: generated members of a generic class of another module.
import * from "imported/myt728GenericModel.mt";

ModelBox<ModelItem> b = ModelBox::builder<ModelItem>().item(new ModelItem()).build();
print(b.getItem().id);
print(new ModelBox<ModelItem>(new ModelItem()).toString());
@AllArgsConstructor
class LocalBox extends ModelBox<ModelItem> { public int n; }
LocalBox l = new LocalBox(new ModelItem(), 6);
print(l.n);
print(l.getItem().id);
