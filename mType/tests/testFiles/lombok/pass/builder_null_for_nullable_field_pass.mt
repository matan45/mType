// Null through a builder setter, for a nullable field.
class Label {
    public string text = "x";
    public constructor() { }
}

@Builder
class Parcel {
    public Label label;
    public Label? note;
    public float weight;
}

Parcel parcel = Parcel::builder().note(null).label(new Label()).weight(2).build();
print(parcel.label.text);
print(parcel.note == null);
print(parcel.weight);
