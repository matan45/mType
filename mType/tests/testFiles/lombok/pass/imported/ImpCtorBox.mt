// MYT-652 helper: @ToString and both constructor annotations in an imported file.
@ToString
@NoArgsConstructor
@AllArgsConstructor
class ImpCtorBox {
    private string label;
    private int size;
}
