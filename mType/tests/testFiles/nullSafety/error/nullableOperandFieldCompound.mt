import { String } from "../../lib/primitives/String.mt";
class Label {
    public String? text = null;
    public constructor() {}
}
Label label = new Label();
label.text += 1.5;
print(label.text);
