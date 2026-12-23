// A builder setter takes what its field takes: null only for a nullable one.
class Label {
    public string text = "x";
    public constructor() { }
}

@Builder
class Parcel {
    public Label label;
    public Label? note;
}

print("unreachable");
Parcel parcel = Parcel::builder().note(null).label(null).build();
print(parcel.label.text);
