// MYT-652 helper (imported by the import_* fixtures, not a test itself):
// a @Data @Builder class in its own file.
@Data
@Builder
class ImpPerson {
    private string name;
    private int age;
}
